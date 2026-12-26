param([switch]$TankOnly)
Push-Location (Split-Path -Parent $PSScriptRoot)
try {
    $py=".\.venv\Scripts\python.exe"
    & $py -m ziglang cc -target wasm32-freestanding -nostdlib -std=c++11 -fno-rtti -fno-exceptions -O2 '-Wl,--no-entry' '-Wl,--export=loadAtlas' '-Wl,--export=opening' '-Wl,--export=motion' '-Wl,--export=stats' '-Wl,--export=pose' '-Wl,--export=draw' '-Wl,--export=flipSample' '-Wl,--export=tank' '-Wl,--export=swimmer' '-Wl,--export-memory' tools\habitat_preview.cpp -o .venv\habitat.wasm
    if($LASTEXITCODE){throw "WASM compile failed"}
    $ff= & $py -c "import imageio_ffmpeg; print(imageio_ffmpeg.get_ffmpeg_exe())"
    node tools\aquarium_preview.cjs
    if($LASTEXITCODE){throw "Aquarium validation failed"}
    & $ff -loglevel error -y -f rawvideo -pixel_format rgb565be -video_size 240x240 -framerate 15 -i .venv\aquarium.rgb -vf "scale=480:480:flags=bicubic" -c:v libx264 -preset veryfast -crf 16 -pix_fmt yuv420p -movflags +faststart aquarium_preview.mp4
    if($LASTEXITCODE){throw "Aquarium encode failed"}
    & $ff -loglevel error -y -f rawvideo -pixel_format rgb565be -video_size 240x240 -framerate 15 -t 9.5 -i .venv\aquarium.rgb -filter_complex "split[a][b];[a]palettegen=stats_mode=diff[p];[b][p]paletteuse=dither=bayer:bayer_scale=3:diff_mode=rectangle" -loop 0 aquarium_highlights.gif
    if($LASTEXITCODE){throw "Aquarium GIF encode failed"}
    if($TankOnly){return}
    node tools\habitat_preview.cjs
    if($LASTEXITCODE){throw "Scene validation failed"}
    & $ff -loglevel error -y -f rawvideo -pixel_format rgb565be -video_size 240x240 -framerate 15 -i .venv\habitat.rgb -vf "scale=480:480:flags=bicubic" -c:v libx264 -preset veryfast -crf 16 -pix_fmt yuv420p -movflags +faststart habitat_preview.mp4
    if($LASTEXITCODE){throw "Video encode failed"}
    & $ff -loglevel error -y -ss 100 -i habitat_preview.mp4 -c:v libx264 -preset veryfast -crf 16 -movflags +faststart creek_preview.mp4
    if($LASTEXITCODE){throw "Creek clip encode failed"}
    Get-ChildItem habitat* | Select-Object Name,Length
} finally {
    Pop-Location
}
