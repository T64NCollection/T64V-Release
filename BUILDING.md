# Build T64V v1.0

Install VitaSDK and Python 3. Set `VITASDK` to your SDK directory or put its build tools on PATH. The reference build used the VitaSDK toolchain with GCC 15.2.0.

From the repository root, run:

```sh
python3 tools/build_release.py
```

The installer is written to `build/release/T64V_v1.0.vpk`. Use `--output` to select a new build directory. The build uses the included libvita2d inputs and links against VitaSDK. The ROM is needed at runtime after installation.

[Installation](INSTALLATION.md) · [Third-party notices](THIRD_PARTY_NOTICES.md) · [Source and asset provenance](PROVENANCE_REVIEW.md)
