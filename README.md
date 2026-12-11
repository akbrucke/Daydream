![GitHub Release](https://img.shields.io/github/v/release/akbrucke/Daydream?color=%23722D2D) [![Windows](https://custom-icon-badges.demolab.com/badge/Windows-0078D6?logo=windows11&logoColor=white)](#) [![Linux](https://img.shields.io/badge/Linux-FCC624?logo=linux&logoColor=black)](#)  

# Daydream
Analog-modeled 4-band tube mastering equalizer made with JUCE Framework and chowdsp_wdf, vibe-coded and then refined with a human touch  

## Overview & Design Philosophy  

Daydream is a 4-band stereo mastering equalizer built around physical Wave Digital Filter (WDF) circuit modeling and zero-delay-loop passive EQ stages. Daydream models the dynamic interaction between magnetic coupling transformers, cathode-bypassed triode gain stages, and program-dependent EQ networks. Every nonlinear stage and filter band operates inside a selectable 8x or 16x linear phase oversampled domain. Extensive oversampling ensures that the WDF-modeled circuits sound exceptional, and prevents unwanted aliasing.  

## Signal Flow & Circuit Architecture

Audio enters Daydream through the Input Trim, passes through a calibrated drive offset into the Input Iron transformer and 12AX7 triode stage, flows sequentially through the four passive-style EQ bands, and exits through a 12AU7 recovery triode, Output Iron transformer, and Output Trim.  

* **Input & Output Iron Transformers:** Modeled as WDF magnetizing inductance networks with series winding resistance and 600 Ω termination. At low signal levels, subtle permeability bloom enriches micro-detail and low-end weight; under higher flux, soft core saturation rounds transient peaks organically.  

* **Reactive 12AX7 & 12AU7 Triode Stages:** Each triode stage models an asymmetric grid-to-plate conduction root coupled with a reactive cathode bypass network and interstage AC coupling capacitor. Sustained program energy charges the cathode network, dynamically shifting operating bias and gently polishing high-frequency Miller capacitance under heavy drive.  

## 4-Band Equalizer Topology  

Daydream pairs broad Baxandall-style shelving bands at the frequency extremes with two distinct midrange topologies engineered for musical mastering balance:  

* **AIR:** Smooth, wide-slope upper-harmonic lift or gentle top-end attenuation without Nyquist cramping or brittle sibilance.  

* **HIGH-MID:** Linear RC bandpass feeding the 12AU7 recovery stage. Gentle boosts remain wide and liquid, tightening smoothly in Q as gain increases.  

* **LOW-MID:** Phase-coherent zero-delay-loop inductor bell paired with magnetic core permeability saturation on resonant peaks for authoritative warmth and punch.  

* **LOW:** Broad, foundational sub and bass contour that integrates naturally with the Input and Output Iron low-frequency hysteresis.  

## Utility Features  

The unified top header houses global gain staging, circuit engagement, oversampling, and window scaling. Shift + drag links the input and output trim controls, allowing you to drive into the plugin without an output increase. The lower-right panel provides real-time telemetry across the tube and transformer stages. FLUX displays combined 12AX7/12AU7 triode drive and grid activity (0–100%).  

### Default Calibration  

Daydream incorporates an internal +2.0 dB nominal drive offset into the Input Iron and triode stages paired with a −0.95 dB unity makeup calibration prior to the Output Trim. With IN and OUT Trims at 0.0 dB and all four EQ bands flat, mastering material normalized around −18 to −14 LUFS short-term sits directly in the circuit's linear-to-warm sweet spot without altering overall level.  

## Screenshots  

<img width="360" height="754" alt="Daydream" src="https://github.com/user-attachments/assets/3ba7820b-a527-4edb-bb5e-7b9a8df58e55" />  

## Installation
Currently, Daydream is released for Windows (VST3, CLAP) and Linux (CLAP.) Mac releases are coming soon. To grab the latest prebuilt release, head to the [releases page.](https://github.com/akbrucke/Daydream/releases) Included with the release download is a thorough user manual.  

If building from source, Daydream uses CMake and automatically fetches JUCE, chowdsp_wdf, and CLAP during configuration.  

## Building from Source (Windows)  

### Prerequisites
* **Git**
* **CMake 3.22 or newer**
* **Visual Studio 2022** (Community Edition or newer) with the **Desktop development with C++** workload installed

### Build Steps

1. Clone the repository
   
2. Open a terminal in the root folder and run  
`cmake -B build -G "Visual Studio 17 2022" -A x64`  
And then compile the release build:  
`cmake --build build --config Release`

3. Locate & Install the VST3/CLAP Plugin  
The finished VST3 bundle/CLAP plugin will be located in `build\Daydream_artefacts\Release`  
Copy `Daydream.vst3` into your system VST3 folder so your DAW can detect it.  
On Windows, this would be: `C:\Program Files\Common Files\VST3\`  
Or, for CLAP, copy `Daydream.clap` into `C:\Program Files\Common Files\CLAP`  

## Building from Source (macOS, Apple silicon)

### Prerequisites
* **Xcode Command Line Tools**  
* **Homebrew**  
* **CMake 3.22 or newer**  
* **Ninja**  
(Full Xcode is not required)  

### Build Steps

1. Clone the repository  

2. Open a terminal in the root folder and run  
`cmake -B build -G Ninja -DCMAKE_BUILD_TYPE=Release`   
then `cmake --build build`  

3. Locate & Install the VST3/AU Plugin  
The finished VST3/AU bundles will be located in `build/Daydream_artefacts/Release`  
Copy `Daydream.vst3` into your system VST3 folder so your DAW can detect it.  
On macOS, this would be: `~/Library/Audio/Plug-Ins/VST3/`  
Or, for AU, copy `Daydream.component` into `~/Library/Audio/Plug-Ins/Components/`  

## Building from Source (Linux)  

### Prerequisites  

- Daydream requires standard C++ build tools along with X11, FreeType, ALSA, and WebKit/GTK to compile CLAP targets on Linux. The CMakeLists.txt automatically fetches JUCE and CLAP.  

### Build Steps  

1. Clone the repository  

2. Open a terminal in the root folder and run:  
`cmake -B build -DCMAKE_BUILD_TYPE=Release`  
And then compile the CLAP release target:  
`cmake --build build --config Release --target Daydream_CLAP`  

3. Locate & Install the CLAP Plugin  
The finished CLAP binary will be located at `build/Daydream_artefacts/Release/CLAP/Daydream.clap`  
Copy `Daydream.clap` into your local CLAP folder so your DAW can detect it:  
`~/.clap` 

## Changelog  
DAYDREAM v1.0.5 (Built December 11th, 2026)  
-Switched from minimum-phase IIR oversampling to linear-phase FIR  
-Re-calibrated internal gain staging  

DAYDREAM v1.0.0 (Built December 6th, 2026)  
-Released  
