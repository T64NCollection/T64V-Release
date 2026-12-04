# Third-party notices

This file accompanies the T64V v1.0 installer. The license files document the components used in the release build. The source snapshot includes pinned libvita2d code and its MIT notice under third_party/libvita2d/.

| Component | Use | Notices |
| --- | --- | --- |
| libvita2d | Rendering library | [MIT license](licenses/libvita2d-MIT.txt) |
| VitaSDK Newlib | C library, math library and startup support | [Newlib](licenses/newlib-COPYING.NEWLIB.txt), [Libgloss](licenses/newlib-COPYING.LIBGLOSS.txt) |
| Vita SDK headers and toolchain | System interfaces and generated import stubs | [vita-headers](licenses/vita-headers-MIT.md), [vita-toolchain](licenses/vita-toolchain-MIT.txt) |
| GCC 15.2.0 runtime | Compiler runtime support | [GPLv3](licenses/gcc-COPYING3.txt), [GCC Runtime Library Exception](licenses/gcc-COPYING.RUNTIME.txt) |
| Brad Conte's SHA-256 | ROM verification | The author released the implementation into the public domain. T64V carries an adapted version. |

- libvita2d source revision [03fdda9b83a2](https://github.com/xerpi/libvita2d/tree/03fdda9b83a20bead980e52255575a112e5f8308).
- VitaSDK Newlib source revision [64aa7aa33d4f](https://github.com/vitasdk/newlib/tree/64aa7aa33d4f380451a1f100d19589226cdad334).
- VitaSDK headers source revision [ebc8f4f7ac83](https://github.com/vitasdk/vita-headers/tree/ebc8f4f7ac8313fe4f74ca95724116b224bad184).
- Vita toolchain source revision [c527abce028d](https://github.com/vitasdk/vita-toolchain/tree/c527abce028df33f5281e9ed4994c25fcef53c7d).
- GCC [15.2.0 sources](https://gcc.gnu.org/releases.html) and [Runtime Library Exception FAQ](https://www.gnu.org/licenses/gcc-exception-3.1-faq.html).
- [Brad Conte's upstream acknowledgement and dedication](https://github.com/B-Con/crypto-algorithms/tree/cfbde48414baacf51fc7c74f275190881f037d32).
