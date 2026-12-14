# VST — Project Snapshot (stack=Generic Repository, mode=sliced)

## Project Overview & Stack Summary

- **Repository:** `VST`
- **Detected Stack:** `Generic Repository` (`generic`)
- **Tracked/Text Files Scanned:** `54` files (107.4 KB excluding build/cache/binary/secrets)
- **Top File Types:** `.cpp` (27), `.mm` (20), `.h` (4), `.jucer` (1), `.txt` (1), `.c` (1)

## Git Status, Recent Commits & Redacted Env
```

-- git log -n 8 --oneline --
079d64a Match DSP upgrades from ESP32
ccbdd6c Radio_buttons
f022d22 bug fixes
b8b27da fixes
0c34034 latest bug free
fc774bf Bug free
162bd1f Bug free
099cbc1 Bug free
```

## Project File Tree (Filtered)
```
  Pitch.jucer                                                      3795 bytes
  JuceLibraryCode/JuceHeader.h                                     2026 bytes
  JuceLibraryCode/JucePluginDefines.h                              5145 bytes
  JuceLibraryCode/ReadMe.txt                                        589 bytes
  JuceLibraryCode/include_juce_audio_basics.cpp                     209 bytes
  JuceLibraryCode/include_juce_audio_basics.mm                      208 bytes
  JuceLibraryCode/include_juce_audio_devices.cpp                    211 bytes
  JuceLibraryCode/include_juce_audio_devices.mm                     210 bytes
  JuceLibraryCode/include_juce_audio_formats.cpp                    211 bytes
  JuceLibraryCode/include_juce_audio_formats.mm                     210 bytes
  JuceLibraryCode/include_juce_audio_plugin_client_AAX.cpp          227 bytes
  JuceLibraryCode/include_juce_audio_plugin_client_AAX.mm           226 bytes
  JuceLibraryCode/include_juce_audio_plugin_client_AAX_utils.cpp      233 bytes
  JuceLibraryCode/include_juce_audio_plugin_client_ARA.cpp          227 bytes
  JuceLibraryCode/include_juce_audio_plugin_client_AU_1.mm          227 bytes
  JuceLibraryCode/include_juce_audio_plugin_client_AU_2.mm          227 bytes
  JuceLibraryCode/include_juce_audio_plugin_client_AUv3.mm          227 bytes
  JuceLibraryCode/include_juce_audio_plugin_client_LV2.cpp          227 bytes
  JuceLibraryCode/include_juce_audio_plugin_client_LV2.mm           226 bytes
  JuceLibraryCode/include_juce_audio_plugin_client_Standalone.cpp      234 bytes
  JuceLibraryCode/include_juce_audio_plugin_client_Unity.cpp        229 bytes
  JuceLibraryCode/include_juce_audio_plugin_client_VST2.cpp         228 bytes
  JuceLibraryCode/include_juce_audio_plugin_client_VST2.mm          227 bytes
  JuceLibraryCode/include_juce_audio_plugin_client_VST3.cpp         228 bytes
  JuceLibraryCode/include_juce_audio_plugin_client_VST3.mm          227 bytes
  JuceLibraryCode/include_juce_audio_processors.cpp                 217 bytes
  JuceLibraryCode/include_juce_audio_processors.mm                  216 bytes
  JuceLibraryCode/include_juce_audio_processors_headless.cpp        235 bytes
  JuceLibraryCode/include_juce_audio_processors_headless.mm         234 bytes
  JuceLibraryCode/include_juce_audio_processors_headless_ara.cpp      239 bytes
  JuceLibraryCode/include_juce_audio_processors_headless_lv2_libs.cpp      244 bytes
  JuceLibraryCode/include_juce_audio_utils.cpp                      207 bytes
  JuceLibraryCode/include_juce_audio_utils.mm                       206 bytes
  JuceLibraryCode/include_juce_core.cpp                             193 bytes
  JuceLibraryCode/include_juce_core.mm                              192 bytes
  JuceLibraryCode/include_juce_core_CompilationTime.cpp             209 bytes
  JuceLibraryCode/include_juce_data_structures.cpp                  215 bytes
  JuceLibraryCode/include_juce_data_structures.mm                   214 bytes
  JuceLibraryCode/include_juce_dsp.cpp                              191 bytes
  JuceLibraryCode/include_juce_dsp.mm                               190 bytes
  JuceLibraryCode/include_juce_events.cpp                           197 bytes
  JuceLibraryCode/include_juce_events.mm                            196 bytes
  JuceLibraryCode/include_juce_graphics.cpp                         201 bytes
  JuceLibraryCode/include_juce_graphics.mm                          200 bytes
  JuceLibraryCode/include_juce_graphics_Harfbuzz.cpp                210 bytes
  JuceLibraryCode/include_juce_graphics_Sheenbidi.c                 209 bytes
  JuceLibraryCode/include_juce_gui_basics.cpp                       205 bytes
  JuceLibraryCode/include_juce_gui_basics.mm                        204 bytes
  JuceLibraryCode/include_juce_gui_extra.cpp                        203 bytes
  JuceLibraryCode/include_juce_gui_extra.mm                         202 bytes
  Source/PluginEditor.cpp                                         38533 bytes
  Source/PluginEditor.h                                            2789 bytes
  Source/PluginProcessor.cpp                                      39182 bytes
  Source/PluginProcessor.h                                         8022 bytes
```

## Source & Config Snapshot (15/33 files, mode=sliced)
### `JuceLibraryCode/JuceHeader.h` (2026 bytes, 50 lines)
```cpp
    1: /*
    2: 
    3:     IMPORTANT! This file is auto-generated each time you save your
    4:     project - if you alter its contents, your changes may be overwritten!
    5: 
    6:     This is the header file that your files should include in order to get all the
    7:     JUCE library headers. You should avoid including the JUCE headers directly in
    8:     your own source files, because that wouldn't pick up the correct configuration
    9:     options for your app.
   10: 
   11: */
   12: 
   13: #pragma once
   14: 
   15: 
   16: #include <juce_audio_basics/juce_audio_basics.h>
   17: #include <juce_audio_devices/juce_audio_devices.h>
   18: #include <juce_audio_formats/juce_audio_formats.h>
   19: #include <juce_audio_plugin_client/juce_audio_plugin_client.h>
   20: #include <juce_audio_processors/juce_audio_processors.h>
   21: #include <juce_audio_processors_headless/juce_audio_processors_headless.h>
   22: #include <juce_audio_utils/juce_audio_utils.h>
   23: #include <juce_core/juce_core.h>
   24: #include <juce_data_structures/juce_data_structures.h>
   25: #include <juce_dsp/juce_dsp.h>
   26: #include <juce_events/juce_events.h>
   27: #include <juce_graphics/juce_graphics.h>
   28: #include <juce_gui_basics/juce_gui_basics.h>
   29: #include <juce_gui_extra/juce_gui_extra.h>
   30: 
   31: 
   32: #if defined (JUCE_PROJUCER_VERSION) && JUCE_PROJUCER_VERSION < JUCE_VERSION
   33:  /** If you've hit this error then the version of the Projucer that was used to generate this project is
   34:      older than the version of the JUCE modules being included. To fix this error, re-save your project
   35:      using the latest version of the Projucer or, if you aren't using the Projucer to manage your project,
   36:      remove the JUCE_PROJUCER_VERSION define.
   37:  */
   38:  #error "This project was last saved using an outdated version of the Projucer! Re-save this project with the latest version to fix this error."
   39: #endif
   40: 
   41: 
   42: #if ! JUCE_DONT_DECLARE_PROJECTINFO
   43: namespace ProjectInfo
   44: {
   45:     const char* const  projectName    = "Pitch";
   46:     const char* const  companyName    = "";
   47:     const char* const  versionString  = "1.0.0";
   48:     const int          versionNumber  = 0x10000;
   49: }
   50: #endif
```

### `JuceLibraryCode/JucePluginDefines.h` (5145 bytes, 162 lines)
```cpp
    1: /*
    2: 
    3:     IMPORTANT! This file is auto-generated each time you save your
    4:     project - if you alter its contents, your changes may be overwritten!
    5: 
    6: */
    7: 
    8: #pragma once
    9: 
   10: //==============================================================================
   11: // Audio plugin settings..
   12: 
   13: #ifndef  JucePlugin_Build_VST
   14:  #define JucePlugin_Build_VST              0
   15: #endif
   16: #ifndef  JucePlugin_Build_VST3
   17:  #define JucePlugin_Build_VST3             1
   18: #endif
   19: #ifndef  JucePlugin_Build_AU
   20:  #define JucePlugin_Build_AU               1
   21: #endif
   22: #ifndef  JucePlugin_Build_AUv3
   23:  #define JucePlugin_Build_AUv3             0
   24: #endif
   25: #ifndef  JucePlugin_Build_AAX
   26:  #define JucePlugin_Build_AAX              0
   27: #endif
   28: #ifndef  JucePlugin_Build_Standalone
   29:  #define JucePlugin_Build_Standalone       1
   30: #endif
   31: #ifndef  JucePlugin_Build_Unity
   32:  #define JucePlugin_Build_Unity            0
   33: #endif
   34: #ifndef  JucePlugin_Build_LV2
   35:  #define JucePlugin_Build_LV2              0
   36: #endif
   37: #ifndef  JucePlugin_Enable_IAA
   38:  #define JucePlugin_Enable_IAA             0
   39: #endif
   40: #ifndef  JucePlugin_Enable_ARA
   41:  #define JucePlugin_Enable_ARA             0
   42: #endif
   43: #ifndef  JucePlugin_Name
   44:  #define JucePlugin_Name                   "Pitch"
   45: #endif
   46: #ifndef  JucePlugin_Desc
   47:  #define JucePlugin_Desc                   "Pitch"
   48: #endif
   49: #ifndef  JucePlugin_Manufacturer
   50:  #define JucePlugin_Manufacturer           "yourcompany"
   51: #endif
   52: #ifndef  JucePlugin_ManufacturerWebsite
   53:  #define JucePlugin_ManufacturerWebsite    "www.yourcompany.com"
   54: #endif
   55: #ifndef  JucePlugin_ManufacturerEmail
   56:  #define JucePlugin_ManufacturerEmail      ""
   57: #endif
   58: #ifndef  JucePlugin_ManufacturerCode
   59:  #define JucePlugin_ManufacturerCode       0x4d616e75
   60: #endif
   61: #ifndef  JucePlugin_PluginCode
   62:  #define JucePlugin_PluginCode             0x59656976
   63: #endif
   64: #ifndef  JucePlugin_IsSynth
   65:  #define JucePlugin_IsSynth                0
   66: #endif
   67: #ifndef  JucePlugin_WantsMidiInput
   68:  #define JucePlugin_WantsMidiInput         1
   69: #endif
   70: #ifndef  JucePlugin_ProducesMidiOutput
   71:  #define JucePlugin_ProducesMidiOutput     0
   72: #endif
   73: #ifndef  JucePlugin_IsMidiEffect
   74:  #define JucePlugin_IsMidiEffect           0
   75: #endif
   76: #ifndef  JucePlugin_EditorRequiresKeyboardFocus
   77:  #define JucePlugin_EditorRequiresKeyboardFocus  0
   78: #endif
   79: #ifndef  JucePlugin_Version
   80:  #define JucePlugin_Version                1.0.0
   81: #endif
   82: #ifndef  JucePlugin_VersionCode
   83:  #define JucePlugin_VersionCode            0x10000
   84: #endif
   85: #ifndef  JucePlugin_VersionString
   86:  #define JucePlugin_VersionString          "1.0.0"
   87: #endif
   88: #ifndef  JucePlugin_VSTUniqueID
   89:  #define JucePlugin_VSTUniqueID            JucePlugin_PluginCode
   90: #endif
   91: #ifndef  JucePlugin_VSTCategory
   92:  #define JucePlugin_VSTCategory            kPlugCategEffect
   93: #endif
   94: #ifndef  JucePlugin_Vst3Category
   95:  #define JucePlugin_Vst3Category           "Fx"
   96: #endif
   97: #ifndef  JucePlugin_AUMainType
   98:  #define JucePlugin_AUMainType             'aumf'
   99: #endif
  100: #ifndef  JucePlugin_AUSubType
  101:  #define JucePlugin_AUSubType              JucePlugin_PluginCode
  102: #endif
  103: #ifndef  JucePlugin_AUExportPrefix
  104:  #define JucePlugin_AUExportPrefix         PitchAU
  105: #endif
  106: #ifndef  JucePlugin_AUExportPrefixQuoted
  107:  #define JucePlugin_AUExportPrefixQuoted   "PitchAU"
  108: #endif
  109: #ifndef  JucePlugin_AUManufacturerCode
  110:  #define JucePlugin_AUManufacturerCode     JucePlugin_ManufacturerCode
  111: #endif
  112: #ifndef  JucePlugin_CFBundleIdentifier
  113:  #define JucePlugin_CFBundleIdentifier     com.yourcompany.Pitch
  114: #endif
  115: #ifndef  JucePlugin_AAXIdentifier
  116:  #define JucePlugin_AAXIdentifier          com.yourcompany.Pitch
  117: #endif
  118: #ifndef  JucePlugin_AAXManufacturerCode
  119:  #define JucePlugin_AAXManufacturerCode    JucePlugin_ManufacturerCode
  120: #endif
  121: #ifndef  JucePlugin_AAXProductId
  122:  #define JucePlugin_AAXProductId           JucePlugin_PluginCode
  123: #endif
  124: #ifndef  JucePlugin_AAXCategory
  125:  #define JucePlugin_AAXCategory            0
  126: #endif
  127: #ifndef  JucePlugin_AAXDisableBypass
  128:  #define JucePlugin_AAXDisableBypass       0
  129: #endif
  130: #ifndef  JucePlugin_AAXDisableMultiMono
  131:  #define JucePlugin_AAXDisableMultiMono    0
  132: #endif
  133: #ifndef  JucePlugin_IAAType
  134:  #define JucePlugin_IAAType                0x6175726d
  135: #endif
  136: #ifndef  JucePlugin_IAASubType
  137:  #define JucePlugin_IAASubType             JucePlugin_PluginCode
  138: #endif
  139: #ifndef  JucePlugin_IAAName
  140:  #define JucePlugin_IAAName                "yourcompany: Pitch"
  141: #endif
  142: #ifndef  JucePlugin_VSTNumMidiInputs
  143:  #define JucePlugin_VSTNumMidiInputs       16
  144: #endif
  145: #ifndef  JucePlugin_VSTNumMidiOutputs
  146:  #define JucePlugin_VSTNumMidiOutputs      16
  147: #endif
  148: #ifndef  JucePlugin_ARAContentTypes
  149:  #define JucePlugin_ARAContentTypes        0
  150: #endif
  151: #ifndef  JucePlugin_ARATransformationFlags
  152:  #define JucePlugin_ARATransformationFlags  0
  153: #endif
  154: #ifndef  JucePlugin_ARAFactoryID
  155:  #define JucePlugin_ARAFactoryID           "com.yourcompany.Pitch.factory"
  156: #endif
  157: #ifndef  JucePlugin_ARADocumentArchiveID
  158:  #define JucePlugin_ARADocumentArchiveID   "com.yourcompany.Pitch.aradocumentarchive.1.0.0"
  159: #endif
  160: #ifndef  JucePlugin_ARACompatibleArchiveIDs
  161:  #define JucePlugin_ARACompatibleArchiveIDs  ""
  162: #endif
```

### `JuceLibraryCode/ReadMe.txt` (589 bytes, 12 lines)
```
    1: 
    2:  Important Note!!
    3:  ================
    4: 
    5: The purpose of this folder is to contain files that are auto-generated by the Projucer,
    6: and ALL files in this folder will be mercilessly DELETED and completely re-written whenever
    7: the Projucer saves your project.
    8: 
    9: Therefore, it's a bad idea to make any manual changes to the files in here, or to
   10: put any of your own files in here if you don't want to lose them. (Of course you may choose
   11: to add the folder's contents to your version-control system so that you can re-merge your own
   12: modifications after the Projucer has saved its changes).
```

### `JuceLibraryCode/include_juce_audio_basics.cpp` (209 bytes, 8 lines)
```cpp
    1: /*
    2: 
    3:     IMPORTANT! This file is auto-generated each time you save your
    4:     project - if you alter its contents, your changes may be overwritten!
    5: 
    6: */
    7: 
    8: #include <juce_audio_basics/juce_audio_basics.cpp>
```

### `JuceLibraryCode/include_juce_audio_devices.cpp` (211 bytes, 8 lines)
```cpp
    1: /*
    2: 
    3:     IMPORTANT! This file is auto-generated each time you save your
    4:     project - if you alter its contents, your changes may be overwritten!
    5: 
    6: */
    7: 
    8: #include <juce_audio_devices/juce_audio_devices.cpp>
```

### `JuceLibraryCode/include_juce_audio_formats.cpp` (211 bytes, 8 lines)
```cpp
    1: /*
    2: 
    3:     IMPORTANT! This file is auto-generated each time you save your
    4:     project - if you alter its contents, your changes may be overwritten!
    5: 
    6: */
    7: 
    8: #include <juce_audio_formats/juce_audio_formats.cpp>
```

### `JuceLibraryCode/include_juce_audio_plugin_client_AAX.cpp` (227 bytes, 8 lines)
```cpp
    1: /*
    2: 
    3:     IMPORTANT! This file is auto-generated each time you save your
    4:     project - if you alter its contents, your changes may be overwritten!
    5: 
    6: */
    7: 
    8: #include <juce_audio_plugin_client/juce_audio_plugin_client_AAX.cpp>
```

### `JuceLibraryCode/include_juce_audio_plugin_client_AAX_utils.cpp` (233 bytes, 8 lines)
```cpp
    1: /*
    2: 
    3:     IMPORTANT! This file is auto-generated each time you save your
    4:     project - if you alter its contents, your changes may be overwritten!
    5: 
    6: */
    7: 
    8: #include <juce_audio_plugin_client/juce_audio_plugin_client_AAX_utils.cpp>
```

### `JuceLibraryCode/include_juce_audio_plugin_client_ARA.cpp` (227 bytes, 8 lines)
```cpp
    1: /*
    2: 
    3:     IMPORTANT! This file is auto-generated each time you save your
    4:     project - if you alter its contents, your changes may be overwritten!
    5: 
    6: */
    7: 
    8: #include <juce_audio_plugin_client/juce_audio_plugin_client_ARA.cpp>
```

### `JuceLibraryCode/include_juce_audio_plugin_client_LV2.cpp` (227 bytes, 8 lines)
```cpp
    1: /*
    2: 
    3:     IMPORTANT! This file is auto-generated each time you save your
    4:     project - if you alter its contents, your changes may be overwritten!
    5: 
    6: */
    7: 
    8: #include <juce_audio_plugin_client/juce_audio_plugin_client_LV2.cpp>
```

### `JuceLibraryCode/include_juce_audio_plugin_client_Standalone.cpp` (234 bytes, 8 lines)
```cpp
    1: /*
    2: 
    3:     IMPORTANT! This file is auto-generated each time you save your
    4:     project - if you alter its contents, your changes may be overwritten!
    5: 
    6: */
    7: 
    8: #include <juce_audio_plugin_client/juce_audio_plugin_client_Standalone.cpp>
```

### `JuceLibraryCode/include_juce_audio_plugin_client_Unity.cpp` (229 bytes, 8 lines)
```cpp
    1: /*
    2: 
    3:     IMPORTANT! This file is auto-generated each time you save your
    4:     project - if you alter its contents, your changes may be overwritten!
    5: 
    6: */
    7: 
    8: #include <juce_audio_plugin_client/juce_audio_plugin_client_Unity.cpp>
```

### `JuceLibraryCode/include_juce_audio_plugin_client_VST2.cpp` (228 bytes, 8 lines)
```cpp
    1: /*
    2: 
    3:     IMPORTANT! This file is auto-generated each time you save your
    4:     project - if you alter its contents, your changes may be overwritten!
    5: 
    6: */
    7: 
    8: #include <juce_audio_plugin_client/juce_audio_plugin_client_VST2.cpp>
```

### `JuceLibraryCode/include_juce_audio_plugin_client_VST3.cpp` (228 bytes, 8 lines)
```cpp
    1: /*
    2: 
    3:     IMPORTANT! This file is auto-generated each time you save your
    4:     project - if you alter its contents, your changes may be overwritten!
    5: 
    6: */
    7: 
    8: #include <juce_audio_plugin_client/juce_audio_plugin_client_VST3.cpp>
```

### `JuceLibraryCode/include_juce_audio_processors.cpp` (217 bytes, 8 lines)
```cpp
    1: /*
    2: 
    3:     IMPORTANT! This file is auto-generated each time you save your
    4:     project - if you alter its contents, your changes may be overwritten!
    5: 
    6: */
    7: 
    8: #include <juce_audio_processors/juce_audio_processors.cpp>
```

