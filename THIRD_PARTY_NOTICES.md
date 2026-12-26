# Third-party notices

## Qt 6.8.3

CraftFlow uses unmodified official Qt libraries obtained through the Qt Project's
archive mirrors with `aqtinstall`. Qt is available under commercial and open-source
licenses. For open-source distribution, verify and comply with the applicable LGPLv3
or GPL terms, keep Qt dynamically linked, and include the Qt license notices required
by the distribution.

The project links only these Qt modules and their transitive dependencies:

- Qt Core
- Qt Gui
- Qt Widgets
- Qt Network (deployed transitively by Qt)
- Qt Svg (deployed transitively by Qt)

No Qt example source, Alibaba International Station asset, Accio Work asset, GitHub
template code, executable, macro, or remote script was copied into this repository.

Microsoft Prompt Flow is cited only as an architectural reference for separated
multi-role prompt workflows. No Prompt Flow source or runtime dependency is bundled.
See `docs/OPEN_SOURCE_RESOURCES.md` for the pinned commit, MIT license verification
hash, and security scope.

The deployed Microsoft Visual C++ runtime is governed by Microsoft's redistributable
runtime terms and is copied by the official `windeployqt` tool.

