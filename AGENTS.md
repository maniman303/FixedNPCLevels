# AGENTS.md

This file describes the Fallout 4 / CommonLibF4 setup for Fixed NPC Levels. Read it before changing hooks, configuration paths, or runtime behavior.

## 1. Environment and critical paths

| Purpose | Path |
| --- | --- |
| Repository / working directory | `D:\Programowanie\Fallout\FixedNPCLevels` |
| Fallout 4 root | `D:\SteamLibrary\steamapps\common\Fallout 4` |
| Game executable | `D:\SteamLibrary\steamapps\common\Fallout 4\Fallout4.exe` |
| F4SE loader | `D:\SteamLibrary\steamapps\common\Fallout 4\f4se_loader.exe` |
| Game Data directory | `D:\SteamLibrary\steamapps\common\Fallout 4\Data` |
| Plugin install destination | `D:\SteamLibrary\steamapps\common\Fallout 4\Data\F4SE\Plugins\FixedNPCHealthPoints.dll` |
| Runtime configuration root | `<Fallout 4 working directory>\Data\F4SE\Plugins\FixedNPCLevels` |
| Runtime plugin log | `%USERPROFILE%\Documents\My Games\Fallout4\F4SE\FixedNPCHealthPoints.log` |
| Local runtime plugin log | `C:\Users\maniman303\Documents\My Games\Fallout4\F4SE\FixedNPCHealthPoints.log` |
| Ghidra root | `D:\Tools\ghidra_12.2_PUBLIC` |
| Ghidra headless launcher | `D:\Tools\ghidra_12.2_PUBLIC\support\analyzeHeadless.bat` |
| Ghidra project directory | `C:\Users\maniman303\AppData\Local\Temp\opencode\BethesdaGhidraScripts\ghidraprojects\BethesdaGhidraScripts` |
| Ghidra project name | `BethesdaGhidraScripts/f4/ae` |
| Ghidra scripts | `C:\Users\maniman303\AppData\Local\Temp\opencode\ghidra_scripts` |
| Ghidra output files | `C:\Users\maniman303\AppData\Local\Temp\opencode\gh_out` |
| FO4Edit executable | `D:\Mody Fallout 4\Tools\FO4Edit\FO4Edit.exe` |
| FO4Edit Pascal API and examples | `D:\Mody Fallout 4\Tools\FO4Edit\Edit Scripts` |
| Headless record dump tool | `D:\Mody Fallout 4\Tools\FO4Edit\xDump.exe` |
| FO4Edit temporary output | `C:\Users\maniman303\AppData\Local\Temp\opencode\fo4edit` |
| Approved temp area | `C:\Users\maniman303\AppData\Local\Temp\opencode` |
| CommonLibF4 headers | `lib\commonlibf4\include` |
| CommonLibF4 shared REL headers | `lib\commonlibf4\lib\commonlib-shared\include` |
| CommonLibF4 shared sources | `lib\commonlibf4\lib\commonlib-shared\src` |
| Plugin entry point | `src\main.cpp` |
| Hook declarations and implementations | `src\Hooks.h`, `src\Hooks.cpp` |
| Precompiled header | `src\pch.h` |

Shell commands run in PowerShell on Windows. Use dedicated tools for file edits and searches; use the shell for builds and Ghidra headless runs.

## 2. Runtime and address model

- `src\main.cpp` checks for game runtimes older than **1.11.159** and logs them as unsupported. The caller currently ignores `InitModCore`'s return value, so this check does not stop loading.
- The generated CommonLibF4 plugin metadata advertises compatibility with `F4SE::RUNTIME_LATEST`; do not assume an older runtime is supported just because the explicit runtime check passes. Confirm the intended runtime against the bundled CommonLibF4 version support before changing vtable indices or layouts.
- CommonLibF4 configures logging through `F4SE::Init`. The log name comes from the plugin name, `FixedNPCHealthPoints`.
- Ghidra image base: **`0x140000000`**.
- Ghidra addresses returned by scripts are already absolute (`0x14xxxxxxx`). Do not add the runtime image base again.
- `RVA = absolute Ghidra address - 0x140000000`.
- `REL::Offset` takes an **RVA**, not an absolute address:

```cpp
static inline REL::Offset Offset{ 0x123456 };
```

- `REL::Offset::address()` uses `GetModuleHandleA(nullptr)`, the Fallout 4 EXE base.
- Runtime ASLR changes the image base per launch. Never hardcode an observed runtime base.

## 3. Project structure and current behavior

- `xmake.lua` defines the target and plugin as **`FixedNPCHealthPoints`**, builds all `src\**.cpp`, and uses `src\pch.h`.
- `src\main.cpp` initializes F4SE, checks the editor/runtime, and registers a `kGameDataReady` listener.
- The current `kGameDataReady` handler calls `ActorProcessor::Init`; bulk actor processing is still marked TODO.
- `ActorProcessor::Init` resolves the Health actor value from `Fallout4.esm`, form ID `0x2D4`.
- `ActorProcessor::Process` skips deleted, disabled, non-NPC, and PC-level-mult actors. It adjusts uneven NPC level ranges and logs health information; it does not yet write the final health value.
- `NpcProcessor`, `OverridesProcessor`, and `ExceptionManager` exist, but their processing/loading functions are not currently called from `src\main.cpp`.

### Runtime JSON configuration

`Files::GetPluginFiles` resolves paths relative to the game working directory:

```text
Data\F4SE\Plugins\FixedNPCLevels\<subdirectory>
```

- `ExceptionManager::Load` uses the `Exceptions` subdirectory.
- `OverridesProcessor::ProcessAll` uses the `Overrides` subdirectory.
- Only `.json` files are read, case-insensitively.
- Subdirectories and filenames beginning with `_` are ignored.
- Form references accept either `"Plugin.esm|HEX_FORM_ID"` or an object such as `{ "Plugin.esm": 12345 }`.
- The configuration directory name (`FixedNPCLevels`) differs from the DLL/plugin name (`FixedNPCHealthPoints`). Preserve both names.

## 4. Forms and FormIDs

A Fallout 4 **form** is a plugin record: an NPC definition, actor reference, actor value, global, quest, and so on. Each form has a record signature, a plugin-local FormID, and usually an editor ID.

### Record types relevant to this project

| Signature | CommonLibF4 type | Meaning |
| --- | --- | --- |
| `NPC_` | `RE::TESNPC` | Base NPC definition, including level and health data |
| `LVLN` | `RE::TESLevCharacter` | Leveled actor list |
| `ACHR` | `RE::Actor` | Actor reference placed in the world |
| `AVIF` | `RE::ActorValueInfo` | Actor-value definition; Health is `Fallout4.esm` local ID `0x2D4` |
| `GLOB` | `RE::TESGlobal` | Global variable |

`TES4` is the plugin header record, not an ordinary form type.

Do not confuse an `NPC_` definition with an `ACHR` reference. `RE::Actor::GetNPC()` returns the base NPC definition; changing its level or base health affects every actor using that definition, while current and maximum actor values belong to the individual reference.

### Identity and FormID representations

- **Editor ID (`EDID`)**: a human-readable identifier such as an NPC's editor ID. It is unique within its data file, not necessarily across the entire load order. Use it for discovery and debugging, not as the primary key in configuration or save-sensitive data.
- **Plugin-local FormID**: the record's ID without load-order information. Store references as `PluginFilename|LocalFormID` so they survive load-order changes.
- **Runtime/load-order FormID**: the 32-bit ID the running game uses. `RE::TESForm::GetFormID()` returns this form.
- **File-relative FormID**: the representation stored in plugin data, resolved through that plugin's masters. FO4Edit converts between file-relative and runtime IDs; the displayed numbers can legitimately differ.

For a normal plugin, the runtime ID's top byte is the plugin's load-order index. For an ESL/light plugin, the top byte is `FE`, the light-plugin index occupies the next 12 bits, and the object ID is the low 12 bits. For example, `FE00B00D` is light-plugin index `0x00B`, object ID `0x00D`. Never hard-code a load-order-dependent full ID in source or JSON.

Some low IDs are engine-assigned rather than plugin records. In particular, the player base form is `0x00000007` and the player reference is `0x00000014`; do not try to resolve them through a plugin filename.

### Overrides and references

- Multiple plugins can contain records with the same runtime FormID. These are overrides, and the last applicable loaded record wins.
- When inspecting behavior, use the **winning override**, not only the base-game record. An earlier plugin's fields may have been replaced rather than merged.
- An override keeps the original FormID and editor ID. A new record receives a new local FormID.
- In FO4Edit scripts, `RecordByFormID(file, localID, False)` expects a plugin-local ID. `MainRecordByEditorID` expects a record group, not a file handle.
- In FO4Edit scripts, resolve links with `LinksTo` and write links using `GetLoadOrderFormID`; do not compare display strings or hand-compute master indices.
- When cloning a record as new, re-point all links and any `Self` FormIDs to the new record. Copying from a non-master can also add an unintended master dependency.
- From-scratch plugin builds commonly assign FormIDs sequentially. Inserting or deleting records can shift later IDs and break save data. Append new records, preserve a FormID ledger, and verify IDs after every rebuild.
- Do not use `SetLoadOrderFormID` to repair IDs in a plugin created earlier in the same FO4Edit session; the installed xEdit build can leave the record unusable or crash. Prefer append-only creation with validation, or edit the existing plugin in place.

### This repository's form-resolution conventions

- `FormUtil::GetFormId(modname, localId)` accepts a **plugin filename and plugin-local ID**, then builds the runtime ID from the loaded regular or light plugin index.
- Pass only a local ID to that helper. It does not strip an existing load-order prefix, so passing a runtime ID can produce an invalid result.
- `RE::TESForm::GetFormByID` expects a runtime ID. Use `GetFormID()` for runtime IDs and `GetLocalFormID()` when a plugin-local ID is required.
- `RE::TESDataHandler::GetSingleton()->GetFormArray<T>()` enumerates loaded forms of a given type, as `NpcProcessor::ProcessAll` does for `RE::TESNPC`. Keep null checks on array entries.
- `FormUtil::GetFormAs<T>` and `GetFormByIdAs<T>` resolve a form and cast it to the expected type. Keep null checks because missing plugins, missing forms, and type mismatches are all possible.
- JSON form keys must use the local form: `"Plugin.esm|000002D4"` or `{ "Plugin.esm": 724 }`. Never put a full load-order FormID in the string or object.
- Resolve forms after `kGameDataReady`; earlier lookups can fail while the data handler is still loading.
- `ExceptionManager` caches runtime IDs for the current session. Rebuild that cache when configuration is reloaded rather than persisting load-order-dependent IDs.

## 5. Hook conventions

`src\Hooks.h` uses `REL::HookVFT` on `RE::Actor::VTABLE[0]`:

| Hook | Vtable index |
| --- | --- |
| `InitLoadGame` | `0x13` |
| `ShouldBackgroundClone` | `0x89` |
| `Revert` | `0x15` |
| `LoadGame` | `0x12` |

When changing these hooks:

1. Verify the vtable index and signature against the target runtime.
2. Call the original through the corresponding `Hook(...)` object exactly once on every path.
3. Preserve the existing order relative to `ActorProcessor::Process` unless the task requires changing it; the hooks currently differ here.
4. Preserve return values, especially the `bool` returned by `ShouldBackgroundClone`.
5. Keep null checks and avoid processing invalid, deleted, or disabled actors.
6. Keep declarations in `Hooks.h` and implementations in `Hooks.cpp`, following the existing namespace style.

For any future raw-address hooks, `REL::Offset` requires an RVA. Do not hook an ordinary function prologue with `REL::THook`; it only detects existing CALL/JMP instructions. Prefer a direct call site or a supported vtable hook.

## 6. Ghidra workflow

### Headless invocation

```powershell
& "D:\Tools\ghidra_12.2_PUBLIC\support\analyzeHeadless.bat" `
  "C:\Users\maniman303\AppData\Local\Temp\opencode\BethesdaGhidraScripts\ghidraprojects\BethesdaGhidraScripts" `
  "BethesdaGhidraScripts/f4/ae" `
  -process "Fallout4.exe" -noanalysis -readOnly `
  -scriptPath "C:\Users\maniman303\AppData\Local\Temp\opencode\ghidra_scripts" `
  -postScript <Script>.java
```

Filter script output in PowerShell when needed:

```powershell
... 2>&1 |
  Select-String -Pattern "<Script>.java>" |
  ForEach-Object { $_.Line -replace '^.*<Script>\.java> ', '' } |
  Out-String -Width 250
```

### Pitfalls

- Use `-noanalysis -readOnly`; full analysis is slow and unnecessary for targeted queries.
- Ghidra may exit with code **1 even when the script succeeded**. Check stdout or the script's output file.
- `getFunctionContaining(address)` can return null in `.text`. Use an instruction iterator and backward scan to find an enclosing function.
- Write substantial results with `PrintWriter` to `gh_out\<name>.txt`; console output can be truncated.
- Function bodies can report `size=1`; do not trust that value without checking instructions.
- The Fallout 4 executable is stripped. Use descriptive local names for unnamed `FUN_<address>` functions.
- Convert Ghidra addresses to RVAs only when constructing `REL::Offset`.

## 7. FO4Edit workflow

This repository currently builds an F4SE DLL and has no ESP build or FO4Edit scripts. Use this section only when a task requires inspecting or authoring Fallout 4 plugin records. The procedures below come from the verified xEdit 4.1.5 setup documented in `D:\Mody Fallout 4\nearby-settlement-attack-system\docs\toolchain-and-esp-authoring.md`.

### Safety and tool selection

- Prefer `xDump.exe` for read-only record inspection and headless Pascal scripts for repeatable analysis or edits. Use the GUI only for user-driven visual browsing and conflict review.
- Plugins must be **copied, never symlinked**, into the game's `Data` directory. FO4Edit and the Creation Kit can delete and replace files when saving.
- Run record-creation or uncertain edit probes against a throwaway plugin copy. Even a survey script can write back a plugin that it modified in memory during the session.
- Before rebuilding or overwriting a plugin, check whether FO4Edit still has it open. Do not kill an FO4Edit process that may contain unsaved user work.
- Keep generated scripts, dumps, markers, and temporary plugins under the approved FO4Edit temp directory unless the repository explicitly defines another location.

### Inspect records with xDump

`xDump.exe` runs without the GUI. Always pass the plugin filename **relative to `-d:`**, not as an absolute path, so its masters resolve correctly:

```powershell
& "D:\Mody Fallout 4\Tools\FO4Edit\xDump.exe" -fo4 -q `
  -d:"D:\SteamLibrary\steamapps\common\Fallout 4\Data" `
  -dg:NPC_ Fallout4.esm > "C:\Users\maniman303\AppData\Local\Temp\opencode\fo4edit\npc-dump.txt"
```

- Use `-dg:<signatures>` to restrict top-level groups, for example `NPC_`, `QUST`, `GLOB`, `SMQN`, or `SMBN`. Without a filter, a full master dump is very large.
- Batch related queries into one run; loading Fallout 4 and its masters takes time each time.
- Output mixes loader progress with record data. Extract records from `Record Header [S]:` lines, not `Dumping:` progress lines.
- Check `xDumpException.log` beside `xDump.exe` for dump failures. This is separate from `FO4EditException.log`.
- Assert expected record counts and fields after a dump. A plugin that exists and loads cleanly can still be empty or missing the intended changes.

### Run a headless Pascal script

FO4Edit is a GUI executable: calling it with `&` does not reliably wait, and redirected stdout/stderr are empty. Launch it with `Start-Process`, pass `-autoload -autoexit`, and wait explicitly:

```powershell
$fo4Edit = 'D:\Mody Fallout 4\Tools\FO4Edit\FO4Edit.exe'
$script  = 'C:\Users\maniman303\AppData\Local\Temp\opencode\fo4edit\survey.pas'
$marker  = 'C:\Users\maniman303\AppData\Local\Temp\opencode\fo4edit\survey.done'

Remove-Item $marker -Force -ErrorAction SilentlyContinue
$runStart = Get-Date
$p = Start-Process -FilePath $fo4Edit -ArgumentList @(
  '-fo4', '-autoload', '-autoexit', ('-script:"' + $script + '"')
) -PassThru

if (-not $p.WaitForExit(300000)) {
  throw 'FO4Edit did not exit before the timeout; inspect the running process before terminating it.'
}

$ok = ($p.ExitCode -eq 0) -and (Test-Path $marker)
```

- `-autoload` loads the active plugin list. Without it, `FileByIndex` and `MasterByIndex` do not provide a normal game session.
- `-autoexit` makes FO4Edit 4.1.5 exit after the script finishes, including after an uncaught exception.
- Exit code **0** means no uncaught exception, but a script that returns non-zero from `Initialize` can still exit 0. For a build script, require **both** exit code 0 and a completion marker written only after all validation and saving succeeds.
- Do not rely on `AddMessage` output after shutdown. Mirror important messages to a text file and print that file from the PowerShell wrapper.
- Script exceptions go to `D:\Mody Fallout 4\Tools\FO4Edit\FO4EditException.log`. It is never truncated, so compare its `LastWriteTime` with the run start before treating its contents as belonging to the current run.
- `FO4Edit_log.txt` in the same directory primarily records loader and shutdown activity, not script exceptions.

### Pascal-script rules

- Write `.pas` files as **UTF-8 without a BOM**. A BOM can cause a parse error that prevents `-autoexit` from firing.
- Declare locals in the procedure's `var` block. This JvInterpreter build does not support inline local declarations inside a `begin ... end` block.
- Do not use `uses` for local helper units; this interpreter cannot load them. If a build needs shared helpers and ordered steps, concatenate them into one generated script.
- Read `Edit Scripts\xEditAPI.pas` and the bundled examples instead of guessing an API. Useful examples include `SaveAs.pas`, `Copy as override.pas`, `Add into container.pas`, and `List loaded plugins and their masters.pas`.
- `Add(file, signature, True)` can return a top-level group rather than a record. Create or obtain the group first, then add the record inside it. Avoid generic container insertion calls that can silently do nothing.
- After writing a plugin, dump it and verify record counts, intended fields, and FormIDs. Do not accept file existence or a clean load as proof of success.

### Validate in the correct load order

`xDump -check` loads a plugin outside the active load order and can produce false reference warnings, especially for Story Manager records. For authoritative validation, load the plugin in a temporary plugins file with masters first and use FO4Edit's own checker:

```powershell
$fo4Edit  = 'D:\Mody Fallout 4\Tools\FO4Edit\FO4Edit.exe'
$plugins  = 'C:\Users\maniman303\AppData\Local\Temp\opencode\fo4edit\plugins-test.txt'
$plugin   = 'Example.esp'
$checkLog = 'C:\Users\maniman303\AppData\Local\Temp\opencode\fo4edit\check-for-errors.log'

$p = Start-Process -FilePath $fo4Edit -ArgumentList @(
  '-fo4', ('-P:"' + $plugins + '"'), '-autoexit', '-checkforerrors',
  $plugin, ('-R:"' + $checkLog + '"')
) -PassThru
if (-not $p.WaitForExit(300000)) { throw 'FO4Edit validation timed out.' }

Get-Content $checkLog | Select-String 'Done: Checking for Errors'
```

Confirm the final `Done: Checking for Errors` summary rather than relying on the process exiting.

## 8. Build and install

### Requirements

- XMake **3.0.0 or newer**. Although the root project declares 2.8.2, the included CommonLibF4 subproject requires 3.0.0.
- A C++23 compiler supported by XMake, such as MSVC or Clang-CL.

### Configure and build

```powershell
xmake f -m releasedbg -y
xmake build -y
```

Build output:

```text
build\windows\x64\releasedbg\FixedNPCHealthPoints.dll
build\windows\x64\releasedbg\FixedNPCHealthPoints.pdb
```

### Install through XMake

This repository does not include an installer script. The CommonLibF4 rule reads XMake environment variables during configuration and installs the plugin DLL and PDB.

To install into the local Fallout 4 Data directory:

```powershell
$env:XSE_FO4_GAME_PATH = 'D:\SteamLibrary\steamapps\common\Fallout 4'
xmake f -m releasedbg -y
xmake build -y
```

Destination:

```text
<XSE_FO4_GAME_PATH>\Data\F4SE\Plugins\
```

To install through a mod manager's mods directory instead:

```powershell
$env:XSE_FO4_MODS_PATH = 'D:\Path\To\Mods'
xmake f -m releasedbg -y
xmake build -y
```

Destination:

```text
<XSE_FO4_MODS_PATH>\FixedNPCHealthPoints\F4SE\Plugins\
```

`XSE_FO4_MODS_PATH` takes precedence when both variables are set. Without either variable, do not assume XMake will install into the game directory; copy the DLL manually or configure an install directory.

XMake installs only the DLL and PDB. Provision `Data\F4SE\Plugins\FixedNPCLevels\Exceptions` and `Data\F4SE\Plugins\FixedNPCLevels\Overrides` separately if those processors are enabled.

## 9. Runtime verification

Do not launch or play the game on your own unless asked. The user normally tests with `f4se_loader.exe` and provides the log.

After a test, inspect:

```text
%USERPROFILE%\Documents\My Games\Fallout4\F4SE\FixedNPCHealthPoints.log
```

Check for:

- `Finished initialization.`
- `Finished pre-game processing.`
- `Could not load health actor value.` if Health initialization failed.
- `Skipping Actor [...] with PC mult flag.` for expected exclusions.
- `Actor [...] level ... base health ... max health ... health ...` lines from `ActorProcessor`.
- Invalid JSON, missing plugin, or missing configuration-folder messages when testing configuration loading.

Test both a new game and loading an existing save when changing Actor lifecycle hooks. Remember that the bulk processors are not wired into startup yet, so their absence from the log does not by itself indicate a failure.
