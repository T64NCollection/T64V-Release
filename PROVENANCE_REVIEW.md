# Source and asset provenance

The source snapshot contains the native port runtime and its build inputs. The port's behavior was tested against the original game and on both Vita platforms. Players supply a compatible ROM, which the runtime uses for original game graphics, audio, and other resources.

The VPK contains the Vita executable, app metadata, T64V icon and LiveArea files, and the libvita2d notice. The five gameplay and menu screenshots accompany this documentation. The installer uses the project’s Vita branding.

The build includes MIT-licensed libvita2d sources and upstream compiled shaders. The build recipe applies the local duplicate-cleanup fix before compiling the library. VitaSDK supplies the system stubs and runtime libraries. The ROM reader includes an adapted public-domain SHA-256 implementation from Brad Conte. See [third-party notices](THIRD_PARTY_NOTICES.md).

T64V is an independent fan project. All rights in the original game, its assets, and related marks remain with their respective holders. The project makes no claim to those rights.
