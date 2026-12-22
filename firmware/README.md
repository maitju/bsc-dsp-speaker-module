# Püsivara ja ADAU1701 programm

## Koodibaasi ülesehitus

```
Core/                   - STM32CubeMX genereeritud kood. Main.c on siin.
App/                    - kasutajaliidese kood, kasutaja presetid ja üldine rakendus.
Audio/                  - I2S vastuvõtt, FFT analüüs ja automaathäälestuse algoritm.
Dsp/                    - ADAU1701 I2C suhtlus ja Init.
Common/                 - LCD draiver, enkoodri loogika jmt. abifunktsioonid.
USB_DEVICE/             - USB teek.
Drivers/                - CMSIS_FFT ja HAL
AutoEQtool/             - Pythoni skript mõõtetulemuste vastuvõtmiseks ja analüüsiks.
DSP_STM32F405RGT6.ioc   - STM32CubeMX projekti fail.
ADAU1701_DSP.dspproj    - ADAU1701 SigmaStudio projekti fail

```

## Moodulile laadimine
- **Püsivara**: Kompileeri ja lae moodulile kasutades ST-Linki. Kõige lihtsam on seda teha kasutades STM32CubeIDEt.
- **Heliprotsessori programm**: Sigmastudio projekt. Eraldi peale ei pea laadima. Küll aga genereeritud C päisefailid peavad olema Dsp/Gen alamkaustas.