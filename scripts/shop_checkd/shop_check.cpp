// shop_check: the print failure check's comparison as a command-line tool, for the always-on checker
// service (shop_checkd.py), which runs it once per checkpoint. Same engine as the slicer
// (src/slic3r/GUI/FailureCheck.*), so a job checked on the server gets the slicer's verdicts.
//
//   shop_check info <job.gcode>
//       {"checkpoints": [{"index", "kind", "label"}...]}
//   shop_check compare <job.gcode> <camera.json> <index> <base.jpg> <base_z> <cur.jpg> <z> [alignment.json]
//                      [--base-checkpoint <n>]
//       {"verdict": "pass"|"fail"|"unsure", "unexpected_mm2", "missing_fraction", "reasons": [...],
//        "first_layer": bool, "alignment": [[x, y, dx, dy, s]...], "scene_change", "reference_mismatch": bool,
//        "bare_mm2", "recent_mm2", "clean": bool, "stalled_parts", "stall_parts", "stall_ratio"}
//                      [--previous <prev.jpg> <prev_z> <n>] [--bare <empty.jpg> <z>] [--recent <clean.jpg> <z>]
//       --base-checkpoint: base.jpg is checkpoint n's photo (the job's reference was replaced), not the empty plate.
//       --previous: an earlier checkpoint n's photo; material it showed must still be there, and parts must have grown.
//       --bare: an earlier job's empty-plate photo and its Z; unexpected material that looks like it there is bare plate.
//       --recent: this job's latest clean checkpoint photo ("clean" in its result) and its Z; likewise.
//       or {"review_reason": "..."} when the photos cannot be compared.
//
// Prints one JSON object on stdout; exit status 0 unless the arguments or the G-code are unusable.
#include "slic3r/GUI/FailureCheck.hpp"

#include <nlohmann/json.hpp>
#include <turbojpeg.h>

#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <iterator>
#include <string>

using namespace Slic3r::GUI::FailureCheck;
using nlohmann::json;

static bool read_file(const std::string& path, std::string& out)
{
    std::ifstream f(path, std::ios::binary);
    if (!f)
        return false;
    out.assign(std::istreambuf_iterator<char>(f), {});
    return true;
}

static bool decode_jpeg(const std::string& path, Image& img)
{
    std::string bytes;
    if (!read_file(path, bytes) || bytes.empty())
        return false;
    tjhandle tj = tjInitDecompress();
    if (!tj)
        return false;
    int  w = 0, h = 0, sub = 0, cs = 0;
    bool ok = tjDecompressHeader3(tj, reinterpret_cast<const unsigned char*>(bytes.data()), (unsigned long) bytes.size(), &w, &h, &sub, &cs) == 0 &&
              w > 0 && h > 0 && w <= 8192 && h <= 8192;
    if (ok) {
        img.w = w;
        img.h = h;
        img.rgb.assign(size_t(w) * h * 3, 0);
        ok = tjDecompress2(tj, reinterpret_cast<const unsigned char*>(bytes.data()), (unsigned long) bytes.size(), img.rgb.data(), w, 0, h,
                           TJPF_RGB, 0) == 0;
    }
    tjDestroy(tj);
    return ok;
}

static const char* kind_name(CheckpointKind k)
{
    switch (k) {
    case CheckpointKind::Baseline: return "baseline";
    case CheckpointKind::Early: return "early";
    case CheckpointKind::FirstLayer: return "first_layer";
    case CheckpointKind::EarlyLayers: return "early_layers";
    case CheckpointKind::Progress: return "progress";
    }
    return "unknown";
}

static int fail(const std::string& msg)
{
    std::printf("%s\n", json{{"error", msg}}.dump().c_str());
    return 2;
}

int main(int argc, char** argv)
{
    if (argc < 3)
        return fail("usage: shop_check info <gcode> | compare <gcode> <camera.json> <index> <base.jpg> <base_z> <cur.jpg> <z> [alignment.json] [--base-checkpoint <n>]");
    const std::string cmd = argv[1];
    GCodeModel        model;
    std::string       err;
    if (!parse_gcode(argv[2], model, err))
        return fail("cannot read the G-code: " + err);

    if (cmd == "info") {
        json cps = json::array();
        for (const Checkpoint& cp : model.checkpoints)
            cps.push_back({{"index", cp.index}, {"kind", kind_name(cp.kind)}, {"label", checkpoint_label(cp)}});
        std::printf("%s\n", json{{"checkpoints", cps}}.dump().c_str());
        return 0;
    }
    if (cmd != "compare" || argc < 9)
        return fail("unknown command or missing arguments");

    const int         index = std::atoi(argv[4]);
    const Checkpoint* cp    = model.checkpoint(index);
    if (cp == nullptr)
        return fail("the G-code has no checkpoint " + std::to_string(index));
    const bool first_layer = cp->kind == CheckpointKind::Early || cp->kind == CheckpointKind::FirstLayer;

    std::string cam_text;
    CameraModel cam;
    if (!read_file(argv[3], cam_text) || !CameraModel::from_json(cam_text, cam)) {
        std::printf("%s\n", json{{"review_reason", "the camera is not calibrated yet"}}.dump().c_str());
        return 0;
    }
    Image base, cur;
    if (!decode_jpeg(argv[7], cur) || cur.w != cam.width || cur.h != cam.height) {
        std::printf("%s\n", json{{"review_reason", "the camera photo does not match the calibration's size"}}.dump().c_str());
        return 0;
    }
    if (!decode_jpeg(argv[5], base) || base.w != cur.w || base.h != cur.h) {
        std::printf("%s\n", json{{"review_reason", "this job has no reference photo of the empty plate"}}.dump().c_str());
        return 0;
    }
    std::string alignment_path;
    size_t      base_segments = 0;
    Image       previous;
    double      previous_z     = 0;
    int         previous_index = -1;
    Image       bare, recent;
    double      bare_z = 0, recent_z = 0;
    for (int a = 9; a < argc; ++a) {
        if (std::string(argv[a]) == "--previous" && a + 3 < argc) {
            // A photo that cannot be read only skips the check that needs it.
            if (!decode_jpeg(argv[a + 1], previous) || previous.w != cur.w || previous.h != cur.h)
                previous = Image();
            previous_z     = std::atof(argv[a + 2]);
            previous_index = std::atoi(argv[a + 3]);
            a += 3;
        } else if (std::string(argv[a]) == "--bare" && a + 2 < argc) {
            if (!decode_jpeg(argv[a + 1], bare) || bare.w != cur.w || bare.h != cur.h)
                bare = Image();
            bare_z = std::atof(argv[a + 2]);
            a += 2;
        } else if (std::string(argv[a]) == "--recent" && a + 2 < argc) {
            if (!decode_jpeg(argv[a + 1], recent) || recent.w != cur.w || recent.h != cur.h)
                recent = Image();
            recent_z = std::atof(argv[a + 2]);
            a += 2;
        } else if (std::string(argv[a]) == "--base-checkpoint" && a + 1 < argc) {
            const Checkpoint* b = model.checkpoint(std::atoi(argv[++a]));
            if (b == nullptr)
                return fail(std::string("the G-code has no checkpoint ") + argv[a]);
            base_segments = b->segments_done;
        } else
            alignment_path = argv[a];
    }
    Alignment prior;
    if (!first_layer && !alignment_path.empty()) {
        std::string text;
        if (read_file(alignment_path, text)) {
            const json a = json::parse(text, nullptr, false);
            if (a.is_array())
                for (const json& an : a)
                    if (an.is_array() && an.size() >= 4)
                        prior.anchors.push_back({an[0].get<double>(), an[1].get<double>(), an[2].get<double>(), an[3].get<double>(),
                                                 an.size() >= 5 ? an[4].get<double>() : 1.0});
        }
    }
    const CheckResult res = compare(model, *cp, cam, base, std::atof(argv[6]), cur, std::atof(argv[8]), prior, base_segments,
                                    previous, previous_z, previous_index, bare, bare_z, recent, recent_z);
    json              anchors = json::array();
    for (const auto& an : res.alignment.anchors)
        anchors.push_back({an.x, an.y, an.dx, an.dy, an.s});
    const char* verdict = res.verdict == Verdict::Pass ? "pass" : res.verdict == Verdict::Fail ? "fail" : "unsure";
    std::printf("%s\n", json{{"verdict", verdict},
                             {"label", checkpoint_label(*cp)},
                             {"unexpected_mm2", res.unexpected_mm2},
                             {"missing_fraction", res.missing_fraction},
                             {"gone_share", res.gone_share},
                             {"gone_blocks", res.gone_blocks},
                             {"stalled_parts", res.stalled_parts},
                             {"stall_parts", res.stall_parts},
                             {"stall_ratio", res.stall_ratio},
                             {"bare_mm2", res.bare_mm2},
                             {"recent_mm2", res.recent_mm2},
                             {"clean", res.clean},
                             {"reasons", res.reasons},
                             {"first_layer", first_layer},
                             {"alignment", anchors},
                             {"scene_change", res.scene_change},
                             {"reference_mismatch", res.reference_mismatch}}
                            .dump()
                            .c_str());
    return 0;
}
