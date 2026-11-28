# Third-party notices and licence review

This document records attribution and known or unresolved licensing information. It is not a licence grant or confirmation that every file can be redistributed.

## Random Nerd Tutorials

Rui Santos — https://randomnerdtutorials.com/esp32-web-server-gauges/

Affected files: `src/main.cpp`, `data/index.html`, `data/script.js`, `data/style.css`. Preserve the existing original permission notice in `src/main.cpp` and reproduce it in derived web files. The existing source grants permission and requires retention of the original notices. Verify the original downloadable version before treating this as a complete redistribution clearance. Credit Rui and Sara Santos / Random Nerd Tutorials.

## Canvas Gauges 2.1.7

`data/gauge.min.js` contains the MIT licence, copyright (c) 2016 Mykhailo Stadnyk. The full original notice is embedded in the file and must remain intact. Upstream: https://github.com/Mikhus/canvas-gauges

## Font Awesome

`data/Font_Awsome.css` appears to be Font Awesome CSS. Exact version and original notice are not established. Upstream licensing: https://fontawesome.com/license/free . Verify version and applicable code licence, restore the matching original notice and remove the asset if redistribution rights cannot be established. No matching font files are listed in this repository.

## RF4463 and weather-station decoder

`lib/RF4463/` contains a radio driver, examples and Silicon Labs Wireless Development Suite configuration data. No clear licence was found in the inspected driver headers. Identify upstream source, authors, licence and generated configuration redistribution terms. Verify provenance of the packet decoding and digest routines in `src/main.cpp` separately. Do not assume these are original or MIT-licensed. Obtain permission or remove/replace unverified material before public redistribution.

## Other dependencies and assets

PlatformIO dependencies include ESPAsyncWebServer, AsyncTCP, Arduino_JSON, Adafruit BME280 and Adafruit Unified Sensor. Consult the licence files of the exact installed versions; retain notices when redistributing them. Verify provenance of `data/favicon.png`. External README hardware photographs remain subject to their owners' rights; linking is not a licence grant.

## Release checklist

- Preserve existing notices and add attribution to derived web files.
- Verify original tutorial permission and exact third-party versions.
- Resolve RF4463, decoder, Font Awesome and favicon provenance.
- Keep the repository private until unresolved redistribution rights are addressed.
- Do not add a blanket licence over third-party material.
