# JuceStarter

A JUCE audio plugin template for creating VST3, AU, and Standalone audio plugins on macOS and Windows.

## Features

- VST3, AU (macOS only), and Standalone formats
- Builds on macOS and Windows with the same preset commands
- Modern C++23
- Automatic JUCE dependency management via CPM
- Plugin validation via pluginval, wired up as CTest tests
- Unit tests with Catch2, run through CTest alongside pluginval
- One parameter list, `Source/shared/ParameterSpecs.h`, read by the plugin, the wasm engine and the web UI
- One editor, written in React in `ui/`: shown by the plugin in a WebView, and by the web demo
- A playable web demo: the DSP built as WebAssembly, with the same editor
- A manual, `Assets/Manual.md`, shown inside the editor and the demo


## Adding Assets

- Factory presets in `Assets/Presets/` are embedded in the plugin as `BinaryData` (reconfigure after adding one).
- Anything the editor shows, such as an image or a font, is imported by `ui/src/`.

## Manual

`Assets/Manual.md` is what **... → Manual** shows, in the plugin and the demo. Each plugin writes
its own. Only this much Markdown is read:

- `# ` heading, `## ` subheading, `- ` bullet
- Any other line is text, joined to the paragraph or bullet above until a blank line
- No inline formatting, links or images

SampleRealm-Modules' `web/editor/manual.ts` parses it.

## Prerequisites

- CMake 3.25 or higher
- C++23 compatible compiler:
  - **macOS**: Xcode or its Command Line Tools (the `xcode` preset needs the full Xcode app)
  - **Windows**: Visual Studio 2022 or later with the "Desktop development with C++" workload
- Git (for downloading JUCE)
- Node 24+, which builds the editor into the plugin
- **Windows**: Microsoft's WebView2 package, installed once per machine from Windows PowerShell:
  ```powershell
  Register-PackageSource -provider NuGet -name nugetRepository -location https://www.nuget.org/api/v2
  Install-Package Microsoft.Web.WebView2 -Scope CurrentUser -RequiredVersion 1.0.3485.44 -Source nugetRepository
  ```

## Commands

Every command is the same on macOS and Windows, except the rows marked **macOS** or **Windows**.
Each workflow configures, builds and, for tests, runs in one go.

| Task | Command |
|---|---|
| Build the plugin (Debug) | `cmake --workflow --preset debug` |
| Build the plugin (Release) | `cmake --workflow --preset release` |
| Run the unit tests | `cmake --workflow --preset unit` |
| Run the unit tests against a Release build | `cmake --workflow --preset unit-release` |
| Run the unit tests and pluginval | `cmake --workflow --preset test` |
| Run all tests against a Release build | `cmake --workflow --preset test-release` |
| Launch the Standalone app (Debug) | `cmake --build --preset run` |
| Install the plugin for your DAW: **macOS** | Automatic on every build |
| Install the plugin for your DAW: **Windows** | `cmake --build --preset install-windows`, from an administrator prompt |
| Open in an IDE for debugging: **macOS** | `cmake --preset xcode`, then open `build-xcode/JuceStarter.xcodeproj` |
| Open in an IDE for debugging: **Windows** | Open `build-debug\JuceStarter.sln` in Visual Studio after a Debug workflow |

`run` and `install-windows` use the Debug build, so run a Debug workflow such as
`cmake --workflow --preset debug` once first.

The individual steps still work on their own, for example to pass a `-D` option:
```bash
cmake --preset debug -DPLUGINVAL_STRICTNESS=5   # configure
cmake --build --preset test                     # build
ctest --preset debug                            # test
```

`cmake --list-presets=all` lists the presets for your platform: `xcode` only appears on macOS, and
`install-windows` only on Windows.

### What Happens During Build

1. **First time only**: CMake downloads JUCE, pluginval and Catch2 automatically via CPM
   into `.cpm-cache/`, shared by every preset and by `wasm/`
   (configure with `-DENABLE_PLUGINVAL=OFF -DENABLE_UNIT_TESTS=OFF` to fetch only JUCE).
   A build folder made before the cache needs its `_deps/juce-*` removed first
2. **Every build**: Builds `ui/` into the plugin (`npm ci` the first time), and compiles your
   plugin in the selected configuration
3. **macOS only, by default**: Installs plugins to system directories
   (see [System Installation](#system-installation))

## Debugging in Xcode

Generate and open the project with the `xcode` preset (see [Commands](#commands)). To debug the
plugin inside a host:

1. Select your plugin target from the scheme dropdown
2. Go to **Product → Scheme → Edit Scheme**
3. Click **Run** on the left sidebar
4. Under **Executable**, choose **Other** and navigate to executable.

## Unit Tests

Unit tests live in `Tests/` and use [Catch2](https://github.com/catchorg/Catch2). They build into a
`JuceStarter_Tests` executable that links the plugin's code and drives the processor directly.
Run them with the `unit`, `unit-release`, `test` or `test-release` workflow (see [Commands](#commands)).

Like pluginval, the tests are not part of a plain build: the `debug` workflow builds only the plugin.

Add a `.cpp` file to `Tests/` and reconfigure to pick it up. `Tests/TestHelpers.h` has helpers for
setting parameters and processing buffers. Set `-DENABLE_UNIT_TESTS=OFF` to skip them entirely.

## Validating the Plugin

[pluginval](https://github.com/Tracktion/pluginval) loads the built plugin as a host would and
tests it for stability. It is built from source on demand, so there is nothing to install.

```bash
cmake --build --preset debug --target validate   # builds the plugin and pluginval, then validates
```

To run pluginval together with the unit tests, use the `test` workflow (see [Commands](#commands)).

Logs land in `build-debug/pluginval-logs/`. Strictness defaults to 10; use
`-DPLUGINVAL_STRICTNESS=5` (range 1–10) for a faster run, or `-DENABLE_PLUGINVAL=OFF` to skip
pluginval entirely.

The AU test validates the installed component in `~/Library/Audio/Plug-Ins/Components`, since macOS
resolves Audio Units through its registry rather than by path - so it needs `PLUGIN_COPY_AFTER_BUILD`
left on. Steinberg's VST3 conformance validator is off by default, as it pulls ~300MB of SDK for one
extra test; enable it with `-DPLUGINVAL_VST3_VALIDATOR=ON`.

## CI

[`.github/workflows/ci.yml`](.github/workflows/ci.yml) builds the Release plugin on macOS and Windows,
once for each `PLUGIN_LICENSING` (`samplerealm` with no keys or page set), and runs the unit tests and pluginval, which opens
the editor. It runs on every push to `main`, or by hand: **Actions → CI → Run workflow** on GitHub, or `gh workflow run ci.yml`.

Each run's page lists the default build's plugins under **Artifacts** for 30 days: `JuceStarter-macOS.tar.gz` (VST3
and AU) and `JuceStarter-Windows.tar.gz` (VST3). They are unsigned.

## Editor and Web Demo

The demo needs Emscripten (`brew install emscripten`).

| Task | Command |
|---|---|
| Build and test the demo (engine and UI tests) | `cd wasm && cmake --workflow --preset wasm` |
| Serve the demo with live reload at http://localhost:8099 | `cd ui && npm run serve` |
| Typecheck and test the UI on their own | `cd ui && npm run typecheck && npm test` |

- The demo builds to `wasm/build-wasm/<company>-<project>-<version>/`, named from `PLUGIN_COMPANY_NAME`
  (one word) and `project()`'s name and version in `CMakeLists.txt`. Upload that folder; the site embeds its `index.html` in an iframe.
  [`wasm.yml`](.github/workflows/wasm.yml) builds the same folder on GitHub as an artifact of that name, on every push to `main` or by hand.
- The demo's input is made by `ui/src/demo/loop.ts`. For a recording, add it to
  `ui/public/demo/` as AAC (`.m4a`) so Safari can decode it, and decode it in `startAudio`.
- The plugin's editor is `ui/src/Editor.tsx`. Serve the demo to work on it; a plugin build embeds it.
- The wasm build patches JUCE (`cmake/patches/juce-wasm.patch` in SampleRealm-Modules) until JUCE fixes its wasm support.

## Plugin Locations

### Build Artifacts

Paths are shown for macOS. On Windows the Standalone is `JuceStarter.exe` instead of `JuceStarter.app`,
and there is no AU.

**Debug Build:**
- Standalone: `build-debug/JuceStarter_artefacts/Debug/Standalone/JuceStarter.app`
- AU: `build-debug/JuceStarter_artefacts/Debug/AU/JuceStarter.component`
- VST3: `build-debug/JuceStarter_artefacts/Debug/VST3/JuceStarter.vst3`

**Release Build:**
- Standalone: `build-release/JuceStarter_artefacts/Release/Standalone/JuceStarter.app`
- AU: `build-release/JuceStarter_artefacts/Release/AU/JuceStarter.component`
- VST3: `build-release/JuceStarter_artefacts/Release/VST3/JuceStarter.vst3`

### System Installation

**macOS**: copied automatically after every build. Turn this off with
`-DPLUGIN_COPY_AFTER_BUILD=OFF`, though the AU pluginval test then skips.
- **VST3**: `~/Library/Audio/Plug-Ins/VST3/JuceStarter.vst3`
- **AU**: `~/Library/Audio/Plug-Ins/Components/JuceStarter.component`

**Windows**: installed on demand with the `install-windows` preset (see [Commands](#commands)),
because the VST3 folder needs administrator rights.
- **VST3**: `C:\Program Files\Common Files\VST3\JuceStarter.vst3`


## Customization

A new plugin sets these at the top of `CMakeLists.txt`:

```cmake
project(JuceStarter VERSION 0.0.1)    # The plugin's name, and its version
set(PLUGIN_COMPANY_NAME CompanyName)  # One word
set(PLUGIN_MANUFACTURER_CODE Cmpy)    # Four characters, a capital then lower case: the same for all your plugins
set(PLUGIN_CODE Plgn)                 # Four characters, a capital then lower case: this plugin's own
set(PLUGIN_IS_SYNTH FALSE)            # TRUE for an instrument, which then takes MIDI and has no input
```

Then, by hand:

- `STORAGE_KEY` in `ui/src/demo/index.tsx`, where the demo keeps a visitor's presets. Two demos on one site
  with the same key share them.
- With `PLUGIN_LICENSING=moonbase`, the `PLUGIN_MOONBASE_...` values below those in `CMakeLists.txt`, and the panel's logo, `Assets/Logo.svg`.

A preset file ends in the project's name in lower case, here `.jucestarter`, so the files in `Assets/Presets` are
renamed with the project, or replaced by the plugin's own.

Once a plugin has shipped, only its version changes. Hosts find it in saved sessions by the two codes, and the
company and plugin names also name the licence file and salt the machine code of a `samplerealm` licence.

The formats built, and the options a plugin seldom changes, are in `juce_add_plugin` below those.

## Licensing

`PLUGIN_LICENSING` says how the plugin is licensed. A build folder keeps what it was last given.

| | |
|---|---|
| `none` | The default. No licensing code is built in |
| `samplerealm` | Your website's own licence, verified by SampleRealm-Modules and asked for by the activation bar. The plugin works fully without one |
| `moonbase` | [Moonbase](https://moonbase.sh), with its JUCE module and its screens. Without a licence an instrument is silent and an effect passes its input on |

```bash
cmake --preset release -DPLUGIN_LICENSING=moonbase
```

### samplerealm

`-DPLUGIN_REQUIRE_ACTIVATION=ON` asks for the same, and the build folder keeps it as `PLUGIN_LICENSING=samplerealm`.

```bash
cp .env.example .env   # then fill in LICENCE_KEYS and ACTIVATION_URL; .env is ignored by git
source .env            # before configuring
```

- `LICENCE_KEYS` are the licence signing keys the plugin trusts, and `ACTIVATION_URL` your website's activation page.
  Both are read when CMake configures. A build folder remembers what it was last given, so only its first
  configure needs them; to change them, configure with them set.
- Without them the plugin still builds, with a warning for each: no licence verifies, and Activate has no page to
  open. If a `.env` has one that isn't set, configuring fails, so a forgotten `source .env` is caught.
- The licence is `<COMPANY_NAME>/<PRODUCT_NAME>.licence`, for one plugin on one machine.
- Activate opens the page with the machine's code for this plugin. The page sends the licence back to the plugin on
  `127.0.0.1`, or the user copies it and clicks Paste, or downloads it and clicks Import.
- A sandboxed host, such as GarageBand, keeps its own licence file, so it is activated once itself.

### moonbase

- The account's address, the product's id and the account's public key, from Moonbase's dashboard, go at the top of
  `CMakeLists.txt`: `PLUGIN_MOONBASE_ENDPOINT`, `PLUGIN_MOONBASE_PRODUCT`, and `PLUGIN_MOONBASE_PUBLIC_KEY`, a file
  holding the key as the dashboard gives it. None is a secret. While one is empty the panel says which, and the
  plugin is unlicensed. The API key never goes in the plugin.
- The code is SampleRealm-Modules' `MoonbaseLicence`, built in by `add_moonbase_licence`. A setting left out of that
  call takes SampleRealm's own, so keep each one there.
- `PLUGIN_OFFLINE_PAGE` in `CMakeLists.txt` is the web page the panel names for offline activation, where a machine
  file is swapped for a licence file. While it is empty the panel names Moonbase's own.
- `PLUGIN_IS_FREE` in `CMakeLists.txt` is `TRUE` for a plugin that costs nothing, as it is to begin with: the panel
  says so and offers no trial. A free plugin still needs activating. Set it to `FALSE` for one that is sold.
- Without a licence Moonbase's panel shows in place of the editor, an effect fades to its input as it came, and an
  instrument (`PLUGIN_IS_SYNTH`) fades to silence. With one, "Licence" in the "..." menu shows it.
- The plugin plays while Moonbase first reads the stored licence, so a licensed one never starts locked.
- The panel's button opens the activation page in the browser, which activates a licence or starts the trial. The
  plugin asks for the trial itself only when Moonbase refuses its stored licence, as when the computer was removed
  from it, and only on a computer where a trial has already run: it then goes back to what is left of that trial.
- The licence is kept beside the presets, in the user's application data folder under the company and plugin names.
- A licence lasts 14 days without Moonbase being reached. A loaded plugin checks it online at most once a day, as
  Moonbase bills each check, so a removed computer or an ended trial can take a day to lock.
- The panel's colours are `PLUGIN_MOONBASE_COLOURS` in `CMakeLists.txt`, as the editor's are in `ui/src/styles.css`.
  Its font is Orbitron, from the modules. Its logo is `Assets/Logo.svg`: replace it with your own, without CSS
  classes or `xlink`, which JUCE may not read.
- Moonbase's panel offers a newer release, so `UPDATE_URL` isn't used.
- The unit tests run licensed and never ask Moonbase. pluginval runs unlicensed.
- Moonbase's module is pinned by commit in the modules' `cmake/Moonbase.cmake`.

## Update notices

Not with `moonbase`. To tell users when the website has a newer version, set `UPDATE_URL` in `.env` to the plugin's
page there, as `https://example.com/plugins/example`. It is read and remembered like `LICENCE_KEYS`, until it is
taken out of `.env`; unset, the plugin never asks.

- Once a day at most, after an editor opens, the plugin asks `<UPDATE_URL>/version` for `{"version":"0.0.2"}`.
- A newer version puts a dot on the "..." button and "v0.0.2 available" in its menu, which opens `UPDATE_URL`.
  The plugin downloads nothing.
- "Check for updates" in the menu turns it off. What it heard is kept in `<COMPANY_NAME>/<PRODUCT_NAME>.updates`.
- The unit tests never ask. pluginval does in a build with `UPDATE_URL`, as it opens editors.

## Shared code

The editor's shared parts, the `samplerealm` licence, the update notices, the web demo's shell and its build come from
[SampleRealm-Modules](https://github.com/nmorgan94/SampleRealm-Modules). One line in
`ui/package.json` says which copy the plugin, wasm and web builds all use:

```json
"@samplerealm/modules": "github:nmorgan94/SampleRealm-Modules#<full commit id>"
"@samplerealm/modules": "file:../../SampleRealm-Modules"
```

The first is what's committed; the second uses a local folder. Run `npm install` in `ui/` after changing it.
