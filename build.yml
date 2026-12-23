name: Build VST3 (Windows)
on: [push, workflow_dispatch]
jobs:
  win:
    runs-on: windows-latest
    steps:
      - uses: actions/checkout@v4
      - name: Configure
        run: cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
      - name: Build
        run: cmake --build build --config Release --target VocalForge_VST3
      - name: Collect
        shell: pwsh
        run: |
          $v = Get-ChildItem -Path build -Recurse -Directory -Filter "*.vst3" | Select-Object -First 1
          New-Item -ItemType Directory -Force dist | Out-Null
          Copy-Item $v.FullName -Destination dist -Recurse
          Get-ChildItem dist
      - uses: actions/upload-artifact@v4
        with:
          name: MUSIC-Vocal-Forge-VST3-folder
          path: dist
      - name: Installer (Inno Setup)
        continue-on-error: true
        shell: pwsh
        run: |
          choco install innosetup -y --no-progress
          & "C:\Program Files (x86)\Inno Setup 6\ISCC.exe" installer.iss
      - uses: actions/upload-artifact@v4
        with:
          name: MUSIC-Vocal-Forge-Installer
          path: Output
          if-no-files-found: warn
