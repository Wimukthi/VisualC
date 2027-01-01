# Preferences and project properties

[Guide](README.md) · [Windows setup](installation.md) · [Reference](reference.md)

## Tools → Settings

Press **Ctrl+,**. These choices belong to your Windows account. Restore defaults stages the original values. OK applies them and Cancel discards the dialog edits.

![VisualC settings in dark mode](images/options.png)

| Setting | Effect |
| --- | --- |
| Theme | Follow Windows or force light or dark. Windows high contrast takes priority. |
| Editor size | 10–32 device-independent pixels. The monitor DPI determines the physical size. |
| Tab width | Inserts 1–8 spaces when you press Tab in the editor. |
| Grid spacing | 2–32 device-independent pixels. Format → Snap to Grid turns snapping on or off. |
| Syntax highlighting | Color C keywords, strings, comments and calls. |
| Automatic completion | Offer suggestions while typing. Ctrl+Space remains available for manual requests. |
| Live C diagnostics | Analyze after a typing pause. Ctrl+Shift+D runs a manual check. |
| Show output on build errors | Expand the output pane after a failed build. Ctrl+L toggles it manually. |
| Confirm control deletion | Prompt before removing a selected widget. The corresponding C function remains in the source. |
| Restore window layout | Remember tool windows, toolbar visibility and snap state at normal exit. |
| Check for updates at startup | Check the GitHub release feed. Download and installation require confirmation. |

Preferences live under `HKCU\Software\VisualC`. The layout lives in the working directory under `build\workspace.ini`. Windows owns file pickers, some scrollbars, high-contrast rendering and elevation prompts. Their colors can differ from a forced IDE theme. Embedded ActiveX content uses the component’s own renderer.

## Project → Project Properties

Press **Alt+Enter**. Click OK, then **Ctrl+S** to persist the settings with the form project.

![Project properties](images/project.png)

| Field | How it changes the app |
| --- | --- |
| Export name | Suggested EXE filename and product metadata. Use up to 48 letters, numbers, underscores or hyphens. |
| Version | Three integers from 0 to 65535, such as `1.2.0`. Written to the Windows version resource. |
| Startup form | The first window. Closing it ends the application's message loop. |
| Appearance | Select system, light or dark for all generated forms independently of the IDE. |
| Optimization | Choose speed **/O2**, size **/O1** or disabled **/Od**. Debug sessions use **/Od**. |
| Warnings | Choose whether warnings fail compilation. Strict mode is on by default. |
| Warning level | High **/W4** or standard **/W3**. |
| Release symbols | Compile with **/Z7** and generate a PDB. Export tries to copy it beside the EXE with an additional `.pdb` suffix. An existing symbol file is preserved. |

The bundled LLVM toolchain maps these options to Clang equivalents. Speed, size and unoptimized builds use `-O2`, `-Os` and `-O0`. Strict mode adds `-Werror`, and release symbols use CodeView and a PDB.

Keep symbol files private when they contain local paths or source information. Distribute the exported EXE and any external assets, databases or required registered components.
