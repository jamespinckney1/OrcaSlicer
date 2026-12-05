# iSANMATE 1.75 mm filament lineup - manufacturer print settings (retrieved 2026-12-04)

44 distinct iSANMATE products. isanmate.com is a WordPress/WooCommerce wholesale (OEM/ODM) site, not Shopify: `products.json` returns 404 on both hosts. The full catalogue (304 items, 4 of them printers) was read from the WooCommerce Store API (`/wp-json/wc/store/v1/products`). Amazon.com search and product pages were readable directly (bullets plus A+ tables). Two gallery images were read by eye: the PETG HF settings card and the 2026 Matte PLA settings card. Seven iSANMATE TDS PDFs were read: PETG, PLA, PLA+ i6, ABS, ASA (XC187), PETG-CF and PETG-GF. The PA6-CF, PA12-CF, CF-PC, ASA-CF and older ASA TDS were not read because the fetch quota ran out.

Conventions (same as sunlu/yoopai/creality):
- **Source preference:** isanmate.com wins over Amazon, and the losing values go in `notes`. A field the site does not publish is filled from Amazon, and the note says so.
- **Drying:** `drying_temp_c` is the LOWER bound and `drying_hours` the UPPER bound.
- **Fan:** `fan_pct` is the published upper bound.
- **Single values:** a single published temperature sets min = max.
- **Density:** recorded only when a single value is published for that line or in the TDS linked from its pages. Ranges such as 1.22-1.23 and 1.26-1.30 are left null and given in notes.
- **Generic PLA TDS:** most PLA pages link a generic PLA TDS (1.17 g/cm3, 190-220 C, bed 0-50 C, 30-70 mm/s). Only its density is used.
- **Flags:** `abrasive` is true for CF/GF grades. `hardened_nozzle_required` is true only where iSANMATE says so (ASA CF). `enclosure_recommended` is true where iSANMATE says so (ASA, ASA-GF, ASA CF, PEEK) or the TDS gives a chamber temperature (ABS).
- **Spools:** all are 1 kg except the PETG Glow bundle (250 g spools) and PCL (pen packs).

| Product | Material | Nozzle C | Bed C | Max mm/s | Fan % | Density | Drying | Flags |
|---|---|---|---|---|---|---|---|---|
| iSANMATE PETG | PETG | 240-260 | 60-80 | 600 | - | 1.29 | 60C/8h (Amazon) | TDS says 210-235 |
| iSANMATE PETG HF | PETG | 230-260 | 60-80 | 600 | 60 | - | 55C/8h | Amazon only |
| iSANMATE PETG Matte | PETG | 230-270 | 60-70 | 200 | 60 | - | 55C/8h | site pages conflict |
| iSANMATE Upgrade Matte PETG | PETG | 230-270 | 60-80 | 300 | - | - | 60C/8h | Amazon only |
| iSANMATE PETG Glow in the Dark | PETG | 220-245 | 70-80 | - | - | - | - | Amazon only, 250 g |
| iSANMATE PETG Glass Fiber | PETG | 250-270 | 90-100 | 100 | - | - | - | abrasive |
| iSANMATE PETG Carbon Fiber | PETG-CF | 240-260 | 60 | 100 | - | 1.25 | - | abrasive, >=0.6 mm |
| iSANMATE PETG Colorful Carbon Fiber | PETG-CF | null | null | - | - | 1.25 | - | PLA template, nulled |
| iSANMATE PETG Marble | PETG | null | null | - | - | 1.29 | - | PLA template, nulled |
| iSANMATE PLA Basic | PLA | 220 | 35-65 | 300 | 100 | - | 50C/8h | Amazon |
| iSANMATE PLA Pure | PLA | 190-220 | 20-60 | - | - | - | - | food contact |
| iSANMATE Matte PLA | PLA | 190-240 | 35-65 | 300 | 100 | 1.28 | 50C/8h | PLA i6 Matte |
| iSANMATE High Speed Matte PLA | PLA | 190-210 | 25-60 | 600 | - | 1.17 | - | Rapid Matte |
| iSANMATE Rapid PLA | PLA | 200-240 | 25-60 | 600 | - | 1.17 | - | HS-PLA |
| iSANMATE PLA+ Rainbow | PLA | 200-220 | - | 150 | - | - | - | no bed published |
| iSANMATE Rainbow PLA | PLA | 200-220 | 35-60 | 200 | - | 1.17 | - | site only |
| iSANMATE Matte Tri-Color PLA | PLA | 190-220 | 35-60 | 140 | - | 1.17 | - | |
| iSANMATE Silk PLA | PLA | 190-230 | 35-60 | 300 | 70 | 1.17 | 50C/8h | Amazon 190-240 |
| iSANMATE Silk Dual Color PLA | PLA | 190-230 | 45-60 | 100 | - | 1.17 | 50C/8h | |
| iSANMATE Transparent PLA | PLA | 190-220 | 35-60 | 600 | - | 1.17 | - | Amazon 300 |
| iSANMATE PLA Clear Glitter | PLA | 190-220 | 35-60 | 100 | - | - | - | |
| iSANMATE Wood PLA | PLA | 190-230 | 35-60 | 100 | - | - | 50C/8h | 30 % wood, Amazon |
| iSANMATE Wood PLA+ | PLA | 200-220 | 35-60 | 80 | - | 1.17 | - | 20 % wood, >=0.5 mm |
| iSANMATE PLA Glow in the Dark | PLA | 190-220 | 50 | 80 | - | 1.17 | - | |
| iSANMATE PLA Temp Color Change | PLA | 190-220 | 40-60 | 80 | - | 1.17 | - | |
| iSANMATE PLA UV Color Change | PLA | 190-220 | - | - | - | - | - | |
| iSANMATE PLA Marble | PLA | 190-220 | 35-60 | 100 | - | 1.17 | - | |
| iSANMATE Colorful Carbon Fiber PLA | PLA-CF | 200-240 | 35-60 | 300 | - | 1.17 | - | abrasive |
| iSANMATE TPU 95A | TPU | 200-240 | 50 | 80 | - | - | 80C/12h | Amazon HS claims 200 |
| iSANMATE TPU 85A | TPU | 200-250 | 35-50 | 100 | 70 | 1.146 | 80C/12h | 0.6 mm nozzle |
| iSANMATE PEBA 90A | OTHER | - | - | - | - | - | - | use TPU 95A preset |
| iSANMATE ASA | ASA | 240-270 | 80-100 | 100 | 30 | 1.054 | 70C/8h | enclosure |
| iSANMATE ASA-GF | ASA | 250-270 | 90-100 | 100 | - | - | 70C/8h | abrasive, enclosure |
| iSANMATE ASA CF | ASA | 240-270 | 80-100 | 100 | - | - | 70C/8h | hardened, enclosure |
| iSANMATE ABS | ABS | 220-260 | 90-110 | 70 | 50 | 1.06 | - | from TDS |
| iSANMATE PA6 Carbon Fiber | PA-CF | 250-280 | 70-100 | 80 | - | - | - | abrasive |
| iSANMATE PA12 Carbon Fiber | PA-CF | null | null | - | - | - | - | PETG template, nulled |
| iSANMATE PAHT Carbon Fiber | PA-CF | null | null | - | - | - | - | no settings |
| iSANMATE PC Carbon Fiber | PC | null | null | - | - | - | - | PETG template, nulled |
| iSANMATE PEEK | OTHER | 390-430 | 110-150 | 50 | 50 | - | - | chamber 90-150 C |
| iSANMATE PEI 1010 | OTHER | 370-390 | 80-120 | 40 | - | - | - | |
| iSANMATE PPSU | OTHER | 360-390 | 80-120 | 40 | - | - | - | |
| iSANMATE PDS+ | OTHER | 200-220 | - | - | - | - | - | sign filament |
| iSANMATE PCL | OTHER | 80-100 | - | - | - | - | - | 3D pen only |

## Caveats

- **Template copy on isanmate.com:** many spec tables were pasted from another product and are not trustworthy.
  - **PLA template on non-PLA pages.** PETG Colorful CF and PETG Marble show PLA numbers (190-240 C, 35-60 C bed). Their temperatures are null, and the generator falls back to its defaults.
  - **PETG table on other materials.** PA12-CF and PC-CF show the PETG table (240-260 C / 60-80 C / 50-600 mm/s). Their temperatures are null.
  - **ABS table.** It reads "20-240" C with a 50 C bed, a PLA-style entry with a typo. The ABS TDS was used instead.
  - **ASA Glass Fiber table.** It is the PETG table word for word, so the Amazon ASA-GF bullet values were used.
  - **Check before trusting.** Any null-temperature product should be test-printed before use.
- **PETG.** The site spec table (240-260 C) and the PETG TDS (210-235 C, bed 50-80 C, 30-70 mm/s) disagree. The table was recorded. No plain non-HF 1 kg PETG was found on Amazon. The Amazon PETG lines are PETG HF, PETG Matte, Upgrade Matte PETG, Translucent/Glitter Gradient (folded into iSANMATE PETG) and PETG Glow.
- **PETG Matte pages disagree.** Seven site colours say 230-245 C. Gray/White and Amazon say 230-270 C, and Olive says 230-260 C. 230-270 C was recorded. Start near 240 C.
- **Amazon text mislabels products.** Several Amazon PLA listings describe themselves as "PLA Plus" (Rapid PLA, Rapid Matte PLA, clear and rainbow lines). The PETG Glitter Gradient bullet says "PLA Plus Filament Print Temperature: 220-260 C". Names here follow the listing titles.
- **TPU 95A:** the HS TPU 95A Amazon text gives no nozzle or bed temperature; those figures appear only in images, which were not read. The site's old TPU page gives 200-240 C in its table and 220-250 C in its text.
- **Merged lines:**
  - **Silk PLA:** solid, metallic, gradient, tri-color and rainbow silk share one site table.
  - **iSANMATE ASA:** solid, marble and gradient ASA.
  - **PETG HF:** the 2025 "50-400mm/s" listings and the 2026 "PETG HF" listings.
  - **Matte PLA:** the site's PLA i6 Matte, the Amazon 30-300 mm/s listings and the 2026 listings. The 2026 listings say 30-100 mm/s.
  - **Kept separate:** lines whose published numbers differ are separate entries even when they look alike. Examples are PETG Matte vs Upgrade Matte PETG, and Wood PLA (30 %) vs Wood PLA+ (20 %).
- **Not verified:**
  - **TDS not read:** PA6-CF, PA12-CF, CF-PC, ASA-CF and the 2023 ASA TDS.
  - **"PLA i5+":** seen at a third-party retailer (195-220 C, bed 50 C) but not on isanmate.com or Amazon. Not included.
  - **No retail listing:** ABS, the CF/GF nylons, PC-CF and the high-temperature grades are on the wholesale site only. No Amazon listing was found for them.
- **Brand spelling:** the site's own title reads "iSANAMTE" and some pages say "iSANMTE". These are the same brand.
- **Diameter tolerance:** +/-0.02 mm on most site tables and newer Amazon listings, +/-0.03 mm on older Amazon text and A+ tables, and +/-0.05 mm for TPU (site text), PEEK, PEI and PPSU.

## Key sources

- https://www.isanmate.com/wp-json/wc/store/v1/products (WooCommerce Store API, 304 items)
- iSANMATE TDS PDFs: PETG (2024/09), PLA (2022/07), PLA+ i6 (2025/08), ABS (2022/09), ASA XC187 (2024/09), PETG-CF (2022/07), PETG Glass Fiber (2025/08)
- Amazon search `iSANMATE filament` plus per-material searches, and about 40 product pages (ASINs listed under `sources` in isanmate.json)
