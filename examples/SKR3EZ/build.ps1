# Build an SD-card image without editing the user's Config.h or STM32duino installation.
param(
  [ValidateSet('H743', 'H723')][string]$Processor = 'H743',
  [string]$Config = 'examples/SKR3EZ/Config.h',
  [string]$Cli = 'arduino-cli'
)
$ErrorActionPreference = 'Stop'
$root = Split-Path (Split-Path $PSScriptRoot -Parent) -Parent
$cliCommand = Get-Command $Cli -ErrorAction SilentlyContinue
if ($cliCommand) { $Cli = $cliCommand.Source }
elseif ($Cli -eq 'arduino-cli' -and $env:LOCALAPPDATA) {
  $bundledCli = Join-Path $env:LOCALAPPDATA 'Programs/Arduino IDE/resources/app/lib/backend/resources/arduino-cli.exe'
  if (Test-Path -LiteralPath $bundledCli) { $Cli = $bundledCli }
  else { throw 'Arduino CLI not found. Install Arduino IDE 2 or pass -Cli with its executable path.' }
} else { throw 'Arduino CLI not found. Pass -Cli with its executable path.' }
if (![IO.Path]::IsPathRooted($Config)) { $Config = Join-Path $root $Config }
$configText = Get-Content -LiteralPath $Config -Raw
if ($configText -notmatch '(?m)^\s*#define\s+PINMAP\s+BTT_SKR3_EZ\b') {
  throw 'The selected Config.h must set PINMAP BTT_SKR3_EZ'
}
$build = Join-Path $root "build/skr3ez-$Processor"
$sketch = Join-Path $build 'OnStepX'
New-Item -ItemType Directory -Force -Path $sketch | Out-Null
Copy-Item -LiteralPath (Join-Path $root 'src') -Destination $sketch -Recurse -Force
Copy-Item -LiteralPath (Join-Path $root 'OnStepX.ino') -Destination $sketch -Force
Copy-Item -LiteralPath $Config -Destination (Join-Path $sketch 'Config.h') -Force
$checks = @'
#include "src/Common.h"
#include "src/lib/nv/NvConfig.h"
#include "src/lib/nv/device/24xxI2C.h"
static_assert(NV_I2C_ADDRESS == 0x50, "SKR 3 EZ EEPROM address");
constexpr int boardPins[] = {
  AXIS1_STEP_PIN, AXIS1_DIR_PIN, AXIS1_ENABLE_PIN, AXIS1_M2_PIN,
  AXIS2_STEP_PIN, AXIS2_DIR_PIN, AXIS2_ENABLE_PIN, AXIS2_M2_PIN,
  AXIS3_STEP_PIN, AXIS3_DIR_PIN, AXIS3_ENABLE_PIN, AXIS3_M2_PIN,
  AXIS4_STEP_PIN, AXIS4_DIR_PIN, AXIS4_ENABLE_PIN, AXIS4_M2_PIN,
  AXIS5_STEP_PIN, AXIS5_DIR_PIN, AXIS5_ENABLE_PIN, AXIS5_M2_PIN,
  AXIS1_M0_PIN, AXIS1_M1_PIN, AXIS1_M3_PIN,
  #ifdef SERIAL_B_RX
    SERIAL_B_RX, SERIAL_B_TX,
  #endif
  #ifdef SERIAL_C_RX
    SERIAL_C_RX, SERIAL_C_TX,
  #endif
  ADDON_GPIO0_PIN, ADDON_RESET_PIN, AUX1_PIN, AUX2_PIN, AUX3_PIN,
  FEATURE1_TEMPERATURE_PIN, FEATURE2_TEMPERATURE_PIN, FOCUSER_TEMPERATURE_PIN,
  STATUS_LED_PIN, RETICLE_LED_PIN, STATUS_BUZZER_PIN, PEC_SENSE_PIN,
  PPS_SENSE_PIN, LIMIT_SENSE_PIN, AXIS1_SENSE_HOME_PIN, AXIS2_SENSE_HOME_PIN,
  ST4_RA_W_PIN, ST4_DEC_S_PIN, ST4_DEC_N_PIN, ST4_RA_E_PIN
};
constexpr bool uniqueBoardPins() {
  for (unsigned i = 0; i < sizeof(boardPins)/sizeof(boardPins[0]); ++i) {
    if (boardPins[i] == OFF) continue;
    if (boardPins[i] == NV_SOFT_I2C_SDA_PIN || boardPins[i] == NV_SOFT_I2C_SCL_PIN ||
        boardPins[i] == PA11 || boardPins[i] == PA12) return false;
    for (unsigned j = i + 1; j < sizeof(boardPins)/sizeof(boardPins[0]); ++j)
      if (boardPins[i] == boardPins[j]) return false;
  }
  return true;
}
// Check the declared allocation, including currently disabled accessories.
static_assert(uniqueBoardPins(), "SKR 3 EZ resource collision in selected configuration");
// Instantiate the original hardware-Wire API too, without initializing that bus.
// This unused function is removed from the final image by --gc-sections.
void checkHardwareWireCompatibility() { NvDevice24xxI2C<4096> device(Wire, 0x50); }
'@
[IO.File]::WriteAllText((Join-Path $sketch 'board_checks.cpp'), $checks)
$part = if ($Processor -eq 'H743') { 'GENERIC_H743VITX' } else { 'GENERIC_H723VGTX' }
$usb = if ($Processor -eq 'H743') { 'FS' } else { 'HSFS' }
$flashLength = if ($Processor -eq 'H743') { '1e0000' } else { 'e0000' }
# H723 has 320 KiB AXI SRAM. The generic 2.12.0 entry incorrectly passes total SRAM
# as RAM_D1's contiguous linker length; keep allocations inside the physical bank.
$ramBytes = if ($Processor -eq 'H743') { '524288' } else { '327680' }
$output = Join-Path $build 'firmware'
& $Cli compile --fqbn "STMicroelectronics:stm32:GenH7:pnum=$part,usb=CDCgen,xusb=$usb" `
  --build-property 'build.flash_offset=0x20000' `
  --build-property 'build.extra_flags=-DUSE_PWR_LDO_SUPPLY' `
  --build-property "upload.maximum_data_size=$ramBytes" `
  --build-path $output $sketch
if ($LASTEXITCODE) { throw "SKR 3 EZ $Processor build failed" }
$commands = Get-Content (Join-Path $output 'compile_commands.json') -Raw | ConvertFrom-Json
$compiler = $commands[0].arguments[0]
$objdump = Join-Path (Split-Path $compiler -Parent) 'arm-none-eabi-objdump.exe'
$nm = Join-Path (Split-Path $compiler -Parent) 'arm-none-eabi-nm.exe'
$sections = & $objdump -h (Join-Path $output 'OnStepX.ino.elf') | Out-String
if ($LASTEXITCODE -or $sections -notmatch '\.isr_vector\s+\S+\s+08020000') {
  throw 'Image is not linked after the 128 KiB BTT SD bootloader'
}
$map = Get-Content (Join-Path $output 'OnStepX.ino.map') -Raw
if ($map -notmatch "FLASH\s+0x0*8020000\s+0x0*$flashLength\b") {
  throw 'Incorrect application flash region'
}
if ($Processor -eq 'H723' -and $map -notmatch 'RAM_D1\s+0x0*24000000\s+0x0*50000\b') {
  throw 'H723 AXI SRAM linker region exceeds the physical 320 KiB bank'
}
$symbols = & $nm (Join-Path $output 'OnStepX.ino.elf') | Out-String
if ($LASTEXITCODE -or $symbols -notmatch '(?m)^[0-9a-fA-F]+ T SystemClock_Config\r?$') {
  throw 'The board clock override did not replace the weak generic clock routine'
}
$image = Join-Path $build 'firmware.bin'
Copy-Item -LiteralPath (Join-Path $output 'OnStepX.ino.bin') -Destination $image -Force
Write-Output "Built $image; vectors=0x08020000, crystal clock override linked"
