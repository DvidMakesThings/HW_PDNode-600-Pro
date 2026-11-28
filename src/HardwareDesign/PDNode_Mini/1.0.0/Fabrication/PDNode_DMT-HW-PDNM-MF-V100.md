---
title: "Manufacturing Documentation"
running-header: "Manufacturing Documentation - DMT-HW-PDNM-MF-V100"
header-includes:
  - |
    \AtBeginDocument{\renewcommand{\maketitle}{}}
    \AtBeginDocument{\title{Manufacturing Documentation - DMT-HW-PDNM-MF-V100}}
---

```{=latex}
\vspace*{0.36\textheight}
\begingroup\raggedright
\noindent{\fontsize{26}{32}\selectfont\bfseries Manufacturing Documentation\par}
\vspace{2\baselineskip}
```

**Document Number:** DMT-HW-PDNM-MF-V100

**Project Name:** PDNode

**Document Status:** Released

**Author:** David Sipos

**Date:** 2026-11-28

```{=latex}
\par\endgroup
```

\newpage

```{=latex}
\par\ifdim\dimexpr\pagegoal-\pagetotal\relax<6\baselineskip\clearpage\fi
```

## 2. Document References and Revision History

```{=latex}
\par\ifdim\dimexpr\pagegoal-\pagetotal\relax<6\baselineskip\clearpage\fi
```

### 2.1 Applicable Documents

| Name | ID | Date | Description |
| --- | --- | --- | --- |
| PDNode-Mini Schematic | DMT-HW-PDNM-SCH-V100 | 06-11-2026 | Schematic design |
| PDNode-Mini PCB | DMT-HW-PDNM-PCB-V100 | 06-11-2026 | Layout file |



\vspace{1cm}


```{=latex}
\par\ifdim\dimexpr\pagegoal-\pagetotal\relax<6\baselineskip\clearpage\fi
```

### 2.2 Revision History

| Revision ID | Date | Modifier | Changes |
| --- | --- | --- | --- |
| 1.0.0 | 06-11-2026 | David Sipos | Initial design |

\newpage

```{=latex}
\par\ifdim\dimexpr\pagegoal-\pagetotal\relax<6\baselineskip\clearpage\fi
```

## 3. PCB Stackup and Manufacturing Information

```{=latex}
\par\ifdim\dimexpr\pagegoal-\pagetotal\relax<6\baselineskip\clearpage\fi
```

### 3.1 PCB Information

| Parameter | Value |
| --- | --- |
| PCB Size | 188.0 x 151.5 mm |
| Layer Count | 6 |
| PCB Color | Green |
| Design Board Thickness (mm) | 1.5784 |

```{=latex}
\par\ifdim\dimexpr\pagegoal-\pagetotal\relax<6\baselineskip\clearpage\fi
```

### 3.2 Stackup Visualization

```{=latex}
\noindent\begin{minipage}[t]{0.5\linewidth}
\vspace{0pt}
\setlength{\rightskip}{4mm}
\textbf{PCB Manufacturing Options}\par\medskip
\footnotesize
\begin{tabular}{|>{\raggedright\arraybackslash}p{\dimexpr(\linewidth-4mm-3\arrayrulewidth-4\tabcolsep)/2\relax}|>{\raggedright\arraybackslash}p{\dimexpr(\linewidth-4mm-3\arrayrulewidth-4\tabcolsep)/2\relax}|}\hline
\textbf{Manufacturing Option} & \textbf{Selected Value} \\ \hline
PCB Color & Green \\ \hline
Surface Finish & ENIG \\ \hline
FR-4 Tg Grade & Tg135 \\ \hline
Electrical Test & Flying Probe Full Test \\ \hline
Manufacturer Marking & No Marking \\ \hline
Board Outline Tolerance & +/-0.2 mm (Standard) \\ \hline
Product Type & Industrial/Consumer Electronics \\ \hline
Delivery Format & Single PCB \\ \hline
PCB QTY & 5 \\ \hline
ENIG Gold Thickness & 1 uin \\ \hline
Via Covering & Epoxy Filled \& Capped \\ \hline
Specified Stackup & 06161H-3313 \\ \hline
Impedance Controlled & Yes \\ \hline
\end{tabular}
\end{minipage}%
\begin{minipage}[t]{0.5\linewidth}
\vspace{0pt}\raggedleft
\includegraphics[width=\linewidth]{assets/stackup.png}
\end{minipage}
\par\bigskip
```

\newpage

```{=latex}
\par\ifdim\dimexpr\pagegoal-\pagetotal\relax<6\baselineskip\clearpage\fi
```

#### Physical Stackup

| Layer | Type | Material | Thickness (mm) | Er | Loss Tangent |
| --- | --- | --- | --- | --- | --- |
| `\cellcolor[HTML]{FFFFFF}`{=latex} F.SilkS | `\cellcolor[HTML]{FFFFFF}`{=latex} Top Silk Screen | `\cellcolor[HTML]{FFFFFF}`{=latex} Direct Printing | `\cellcolor[HTML]{FFFFFF}`{=latex}  | `\cellcolor[HTML]{FFFFFF}`{=latex}  | `\cellcolor[HTML]{FFFFFF}`{=latex}  |
| `\cellcolor[HTML]{C5DEC5}`{=latex} F.Mask | `\cellcolor[HTML]{C5DEC5}`{=latex} Top Solder Mask | `\cellcolor[HTML]{C5DEC5}`{=latex} Solder Resist | `\cellcolor[HTML]{C5DEC5}`{=latex} 0.02 | `\cellcolor[HTML]{C5DEC5}`{=latex} 3.8 | `\cellcolor[HTML]{C5DEC5}`{=latex} 0 |
| `\cellcolor[HTML]{E4B17F}`{=latex} L1 | `\cellcolor[HTML]{E4B17F}`{=latex} copper | `\cellcolor[HTML]{E4B17F}`{=latex}  | `\cellcolor[HTML]{E4B17F}`{=latex} 0.035 | `\cellcolor[HTML]{E4B17F}`{=latex}  | `\cellcolor[HTML]{E4B17F}`{=latex}  |
| `\cellcolor[HTML]{E7E1A4}`{=latex} Dielectric 1 | `\cellcolor[HTML]{E7E1A4}`{=latex} prepreg | `\cellcolor[HTML]{E7E1A4}`{=latex} 3313 RC57% 4.2mil | `\cellcolor[HTML]{E7E1A4}`{=latex} 0.0994 | `\cellcolor[HTML]{E7E1A4}`{=latex} 4.1 | `\cellcolor[HTML]{E7E1A4}`{=latex} 0.02 |
| `\cellcolor[HTML]{E4B17F}`{=latex} L2 | `\cellcolor[HTML]{E4B17F}`{=latex} copper | `\cellcolor[HTML]{E4B17F}`{=latex}  | `\cellcolor[HTML]{E4B17F}`{=latex} 0.0152 | `\cellcolor[HTML]{E4B17F}`{=latex}  | `\cellcolor[HTML]{E4B17F}`{=latex}  |
| `\cellcolor[HTML]{C2B878}`{=latex} Dielectric 2 | `\cellcolor[HTML]{C2B878}`{=latex} core | `\cellcolor[HTML]{C2B878}`{=latex} 0.55mm H/Hwithout copper | `\cellcolor[HTML]{C2B878}`{=latex} 0.55 | `\cellcolor[HTML]{C2B878}`{=latex} 4.41 | `\cellcolor[HTML]{C2B878}`{=latex} 0.02 |
| `\cellcolor[HTML]{E4B17F}`{=latex} L3 | `\cellcolor[HTML]{E4B17F}`{=latex} copper | `\cellcolor[HTML]{E4B17F}`{=latex}  | `\cellcolor[HTML]{E4B17F}`{=latex} 0.0152 | `\cellcolor[HTML]{E4B17F}`{=latex}  | `\cellcolor[HTML]{E4B17F}`{=latex}  |
| `\cellcolor[HTML]{E7E1A4}`{=latex} Dielectric 3 | `\cellcolor[HTML]{E7E1A4}`{=latex} prepreg | `\cellcolor[HTML]{E7E1A4}`{=latex} 2116 RC54% 4.9mil | `\cellcolor[HTML]{E7E1A4}`{=latex} 0.1088 | `\cellcolor[HTML]{E7E1A4}`{=latex} 4.16 | `\cellcolor[HTML]{E7E1A4}`{=latex} 0.02 |
| `\cellcolor[HTML]{E4B17F}`{=latex} L4 | `\cellcolor[HTML]{E4B17F}`{=latex} copper | `\cellcolor[HTML]{E4B17F}`{=latex}  | `\cellcolor[HTML]{E4B17F}`{=latex} 0.0152 | `\cellcolor[HTML]{E4B17F}`{=latex}  | `\cellcolor[HTML]{E4B17F}`{=latex}  |
| `\cellcolor[HTML]{C2B878}`{=latex} Dielectric 4 | `\cellcolor[HTML]{C2B878}`{=latex} core | `\cellcolor[HTML]{C2B878}`{=latex} 0.55mm H/Hwithout copper | `\cellcolor[HTML]{C2B878}`{=latex} 0.55 | `\cellcolor[HTML]{C2B878}`{=latex} 4.41 | `\cellcolor[HTML]{C2B878}`{=latex} 0.02 |
| `\cellcolor[HTML]{E4B17F}`{=latex} L5 | `\cellcolor[HTML]{E4B17F}`{=latex} copper | `\cellcolor[HTML]{E4B17F}`{=latex}  | `\cellcolor[HTML]{E4B17F}`{=latex} 0.0152 | `\cellcolor[HTML]{E4B17F}`{=latex}  | `\cellcolor[HTML]{E4B17F}`{=latex}  |
| `\cellcolor[HTML]{E7E1A4}`{=latex} Dielectric 5 | `\cellcolor[HTML]{E7E1A4}`{=latex} prepreg | `\cellcolor[HTML]{E7E1A4}`{=latex} 3313 RC57% 4.2mil | `\cellcolor[HTML]{E7E1A4}`{=latex} 0.0994 | `\cellcolor[HTML]{E7E1A4}`{=latex} 4.1 | `\cellcolor[HTML]{E7E1A4}`{=latex} 0.02 |
| `\cellcolor[HTML]{E4B17F}`{=latex} L6 | `\cellcolor[HTML]{E4B17F}`{=latex} copper | `\cellcolor[HTML]{E4B17F}`{=latex}  | `\cellcolor[HTML]{E4B17F}`{=latex} 0.035 | `\cellcolor[HTML]{E4B17F}`{=latex}  | `\cellcolor[HTML]{E4B17F}`{=latex}  |
| `\cellcolor[HTML]{C5DEC5}`{=latex} B.Mask | `\cellcolor[HTML]{C5DEC5}`{=latex} Bottom Solder Mask | `\cellcolor[HTML]{C5DEC5}`{=latex} Solder Resist | `\cellcolor[HTML]{C5DEC5}`{=latex} 0.02 | `\cellcolor[HTML]{C5DEC5}`{=latex} 3.8 | `\cellcolor[HTML]{C5DEC5}`{=latex} 0 |
| `\cellcolor[HTML]{FFFFFF}`{=latex} B.SilkS | `\cellcolor[HTML]{FFFFFF}`{=latex} Bottom Silk Screen | `\cellcolor[HTML]{FFFFFF}`{=latex} Direct Printing | `\cellcolor[HTML]{FFFFFF}`{=latex}  | `\cellcolor[HTML]{FFFFFF}`{=latex}  | `\cellcolor[HTML]{FFFFFF}`{=latex}  |

```{=latex}
\par\ifdim\dimexpr\pagegoal-\pagetotal\relax<6\baselineskip\clearpage\fi
```

### 3.3 Controlled Impedance

```{=latex}
\par\ifdim\dimexpr\pagegoal-\pagetotal\relax<6\baselineskip\clearpage\fi
```

#### Single-Ended Tracks

| Netclass | Impedance (Ohm) | Clearance (mm) | Track Width (mm) |
| --- | --- | --- | --- |
| 50R\_SE\_NonCoplanar | 50 | 0.1502 | 0.1509 |

```{=latex}
\par\ifdim\dimexpr\pagegoal-\pagetotal\relax<6\baselineskip\clearpage\fi
```

#### Differential Pairs

| Netclass | Impedance (Ohm) | Clearance (mm) | Track Width (mm) | Differential Pair Gap (mm) |
| --- | --- | --- | --- | --- |
| 100R\_DP\_NonCoplanar | 100 | 0.1502 | 0.1041 | 0.1502 |
| 50R\_DP\_NonCoplanar | 50 | 0.1502 | 0.4298 | 0.1502 |
| 90R\_DP\_NonCoplanar | 90 | 0.1502 | 0.1356 | 0.1502 |

```{=latex}
\par\ifdim\dimexpr\pagegoal-\pagetotal\relax<6\baselineskip\clearpage\fi
```

#### Profile 100R\_DP - 100R\_DP\_NonCoplanar

| Layer | Clearance (mm) | Track Width (mm) | Differential Pair Gap (mm) |
| --- | --- | --- | --- |
| L1 | 0.1502 | 0.1041 | 0 |
| L6 | 0.1502 | 0.1041 | 0 |

| Signal Layer | Top Reference | Bottom Reference |
| --- | --- | --- |
| L1 | None | L2 |
| L6 | L5 | None |

```{=latex}
\par\ifdim\dimexpr\pagegoal-\pagetotal\relax<6\baselineskip\clearpage\fi
```

#### Profile 50R\_DP - 50R\_DP\_NonCoplanar

| Layer | Clearance (mm) | Track Width (mm) | Differential Pair Gap (mm) |
| --- | --- | --- | --- |
| L1 | 0.1502 | 0.4204 | 0 |
| L6 | 0.1502 | 0.4204 | 0 |

| Signal Layer | Top Reference | Bottom Reference |
| --- | --- | --- |
| L1 | None | L2 |
| L6 | L5 | None |

```{=latex}
\par\ifdim\dimexpr\pagegoal-\pagetotal\relax<6\baselineskip\clearpage\fi
```

#### Profile 90R\_DP - 90R\_DP\_NonCoplanar

| Layer | Clearance (mm) | Track Width (mm) | Differential Pair Gap (mm) |
| --- | --- | --- | --- |
| L1 | 0.1502 | 0.1356 | 0 |
| L6 | 0.1502 | 0.1356 | 0 |

| Signal Layer | Top Reference | Bottom Reference |
| --- | --- | --- |
| L1 | None | L2 |
| L6 | L5 | None |

```{=latex}
\par\ifdim\dimexpr\pagegoal-\pagetotal\relax<6\baselineskip\clearpage\fi
```

### 3.4 Additional Requirements

| Parameter | Value |
| --- | --- |
| Gold Fingers | No |
| Castellated Holes | No |
| Press-Fit Holes | No |
| Edge Plating | No |
| Blind Slots | No |
| Countersink Holes | No |
| Backdrilling | No |
| Deburring / Edge Rounding | No |
| 4-Wire Kelvin Test | No |
| Production File Approval | No |
| Inspection Report | No |
| Impedance Test Report | No |
| UL Marking | No |
| Protective Paper Between PCBs | No |

```{=latex}
\par\ifdim\dimexpr\pagegoal-\pagetotal\relax<6\baselineskip\clearpage\fi
```

#### Remarks

FABRICATION NOTES: None

ASSEMBLY NOTES: None

\newpage

```{=latex}
\par\ifdim\dimexpr\pagegoal-\pagetotal\relax<6\baselineskip\clearpage\fi
```

## 4. Assembly

```{=latex}
\par\ifdim\dimexpr\pagegoal-\pagetotal\relax<6\baselineskip\clearpage\fi
```

### 4.1 Assembly Requirements

| Parameter | Value |
| --- | --- |
| Assembly | Yes |
| Single Sided Assembly | No |
| Both Sides Assembly | Yes |
| Assembled QTY | 5 |

```{=latex}
\par\ifdim\dimexpr\pagegoal-\pagetotal\relax<6\baselineskip\clearpage\fi
```

### 4.2 Assembly Options

| Assembly Option | Selected Value |
| --- | --- |
| Bake Components | No |
| Board Cleaning | No |
| Packaging | ESD + Cardboard |
| Depanel Boards and Edge Rail | No |
| Flying Probe Test | No |
| Function Test | No |
| Photo Confirmation | No |
| Conformal Coating | No |
| Solder Paste | High Temperature |
| Nitrogen Reflow Soldering | No |
| Assembly Remark | No |

```{=latex}
\par\ifdim\dimexpr\pagegoal-\pagetotal\relax<6\baselineskip\clearpage\fi
```

### 4.3 Component List

```{=latex}
\par\ifdim\dimexpr\pagegoal-\pagetotal\relax<6\baselineskip\clearpage\fi
```

#### Top Side (413 components)

| Designator | MPN | MFR | Value | Quantity |
| --- | --- | --- | --- | --- |
| C1, C4, C5, C6, C7, C8, C10, C11, C14, C16, C18, C32, C33, C36, C40, C41, C44, C46, C47, C48, C54, C55, C56, C58, C63, C64, C79, C80, C81, C83, C88, C89, C104, C105, C106, C108, C113, C114, C129, C130, C131, C133, C138, C139, C149, C150, C151, C154, C155, C172, C174, C185, C191, C193 | CL05B104KB54PNC | YAGEO | 100nF 50V | 54 |
| C2, C42, C68, C93, C118, C143 | 0402B102K500NT | FH | 1nF 50V | 6 |
| C3, C43, C168, C182 | CL05A475MP5NRNC | Samsung Electro-Mechanics | 4.7uF 10V | 4 |
| C9, C19 | CL05A225MQ5NSNC | Samsung Electro-Mechanics | 2.2uF 6.3V | 2 |
| C12 | CL21A226MAQNNNE | Samsung Electro-Mechanics | 22uF 25V | 1 |
| C13, C15 | 0402CG120J500NT | FH | 12pF 50V | 2 |
| C25, C27, C160, C161, C162, C163 | CL31A476MPHNNNE | Samsung Electro-Mechanics | 47uF 10V | 6 |
| C26, C28, C45, C72, C97, C122, C147 | CL05A105KA5NQNC | Samsung Electro-Mechanics | 1uF 25V | 7 |
| C29, C31, C152, C153, C156, C157, C166, C167, C177, C178, C180, C189 | CL31A106KBHNNNE | Samsung Electro-Mechanics | 10uF 50V | 12 |
| C49, C69, C74, C94, C99, C119, C124, C144, C170, C171, C173, C175 | EEE1HA101UAP | PANASONIC | 100uF 50V | 12 |
| C52, C53, C77, C78, C102, C103, C127, C128 | 1206B475K500NT | FH | 4.7uF 50V | 8 |
| C57, C82, C107, C132 | CL10A225KO8NNNC | Samsung Electro-Mechanics | 2.2uF 25V | 4 |
| C62, C66, C87, C91, C112, C116, C137, C141 | GRM21BR61H106KE43L | MURATA | 10uF 50V | 8 |
| C73, C98, C123, C148, C190 | 1206B102K202NT | FH | 1nF 2kV | 5 |
| C158, C159, C169, C183, C192 | CL05B103KB5NNNC | Samsung Electro-Mechanics | 10nF 50V | 5 |
| C176, C187 | TAJB107K006RNJ | KYOCERA AVX | 100uF 6.3V | 2 |
| D1, D17 | KT-0805G | Hubei KENTO Elec | Green | 2 |
| D2 | NCD0805R1 | Foshan NationStar Optoelectronics | Red | 1 |
| D3, D4, D6, D9, D11, D13, D15 | TPD4EUSB30DQAR | Texas Instruments | TPD4EUSB30DQAR | 7 |
| IC1 | W25Q128JVPIQ | Winbond Electronics | W25Q128JVPIQ | 1 |
| IC2, IC4 | STM6719SFWB6F | STMicroelectronics | STM6719SFWB6F | 2 |
| IC3 | AT24C256C-XHL-T | Microchip | AT24C256C-XHL-T | 1 |
| IC5 | KSZ8081RNACA-TR | Microchip Technology | KSZ8081RNACA-TR | 1 |
| IC6, IC20, IC21 | AP22653W6-7 | Diodes Incorporated | AP22653W6-7 | 3 |
| IC7 | FSUSB42MUX | onsemi | FSUSB42MUX | 1 |
| IC8 | TCAN1044AVDRBRQ1 | Texas Instruments | TCAN1044AVDRBRQ1 | 1 |
| IC9 | CPC1019N | IXYS Integrated Circuits Division | CPC1019N | 1 |
| IC10 | LMP7701MF/NOPB | Texas Instruments | LMP7701MF/NOPB | 1 |
| IC11 | TCA9548ARGER | Texas Instruments | TCA9548ARGER | 1 |
| IC12 | CD74HC4067QRGYRQ1 | Texas Instruments | CD74HC4067QRGYRQ1 | 1 |
| IC13 | MCP23017T-E/ML | Microchip Technology | MCP23017T-E/ML | 1 |
| IC14, IC15, IC24 | 74AUP1G97GW,125 | Nexperia USA Inc. | 74AUP1G97GW,125 | 3 |
| IC16, IC17, IC18, IC19 | SC87580Q | Southchip | SC87580Q | 4 |
| IC22 | PAC1720-1-AIA-TR | Microchip Technology | PAC1720-1-AIA-TR | 1 |
| IC23, IC28 | AOZ1268AQI | Alpha & Omega Semiconductor Inc. | AOZ1268AQI | 2 |
| IC29 | INA190A1IDCK | Texas Instruments | INA190A1IDCK | 1 |
| IC30 | STM32C5A3VGT6 | STMicroelectronics | STM32C5A3VGT6 | 1 |
| J1 | FTSH-105-01-L-DV-K | Samtec Inc. | FTSH-105-01-L-DV-K | 1 |
| J2 | ARJM11D7-009-AB-EW2 | Abracon LLC | ARJM11D7-009-AB-EW2 | 1 |
| J3 | USB4200-03-A | GCT | USB4200-03-A | 1 |
| J5 | 0525592052 | Molex | 0525592052 | 1 |
| J6, J7, J8, J9 | UJ20-C-H-G-SMT-1-P16-TR | Same Sky (Formerly CUI Devices) | UJ20-C-H-G-SMT-1-P16-TR | 4 |
| J10 | 1720466 | Phoenix Contact | 1720466 | 1 |
| J11 | RJE3A1881411 | Amphenol ICC (Commercial Products) | RJE3A1881411 | 1 |
| L1 | MPZ1608S601ATA00 | TDK | 600R@100MHz 1A | 1 |
| L2 | ACT1210D-101-2P-TL00 | TDK Corporation | 100uH CMC | 1 |
| L3, L4, L5, L6 | 7443551470 | Würth Elektronik | 4.7uH 13A | 4 |
| L7, L8 | IHLP4040EDER1R0M5A | Vishay Dale | 1uH 20A | 2 |
| R1, R2, R3, R6, R7, R8, R25, R27, R37, R38, R49, R51, R58, R61, R75, R80, R89, R101, R111, R123, R133, R145, R155, R167, R171, R172, R173, R177, R178, R192, R212, R219, R222 | 0402WGF1002TCE | UNI-ROYAL | 10K 1% | 33 |
| R4, R47, R70, R71, R72, R73, R74, R76, R77, R78, R231, R232, R233, R234, R235, R236, R237, R238 | 0402WGF3301TCE | UNI-ROYAL(Uniroyal Elec) | 3.3K 1% | 18 |
| R5, R45, R46, R48 | 0402WGF5101TCE | UNI-ROYAL(Uniroyal Elec) | 5.1K 1% | 4 |
| R9, R10, R65, R66, R87, R90, R91, R109, R112, R113, R131, R134, R135, R153, R156, R157 | 0402WGF0000TCE | UNI-ROYAL | 0R 1% | 16 |
| R13, R14, R15, R28, R29, R30, R31, R67, R68, R95, R96, R97, R98, R117, R118, R119, R120, R139, R140, R141, R142, R161, R162, R163, R164, R169, R170 | 0402WGF330JTCE | UNI-ROYAL(Uniroyal Elec) | 33R 1% | 27 |
| R16, R17 | 0402WGF2201TCE | UNI-ROYAL(Uniroyal Elec) | 2.2K 1% | 2 |
| R20, R32, R39, R79, R100, R122, R144, R166, R187, R194, R203, R213, R217, R221 | 0402WGF1003TCE | UNI-ROYAL | 100K 1% | 14 |
| R21, R22, R24, R56, R57, R86, R108, R130, R152, R198, R199, R225 | CRCW04021K00FKED | VISHAY | 1K 1% | 12 |
| R26, R52, R53, R81, R83, R84, R103, R105, R106, R125, R127, R128, R147, R149, R150, R188, R204, R209, R227, R228, R229, R230 | 0402WGF2002TCE | UNI-ROYAL(Uniroyal Elec) | 20K 1% | 22 |
| R35, R69 | 0402WGF4701TCE | UNI-ROYAL(Uniroyal Elec) | 4.7K 1% | 2 |
| R36 | RC0402FR-076K49L | YAGEO | 6.49K 1% | 1 |
| R41, R42, R62, R218 | 0402WGF4700TCE | UNI-ROYAL(Uniroyal Elec) | 470R 1% | 4 |
| R43, R102, R124, R146, R168, R216 | 1206W4F1004T5E | UNI-ROYAL | 1M 1% | 6 |
| R50 | 0402WGF2000TCE | UNI-ROYAL(Uniroyal Elec) | 200R 1% | 1 |
| R63, R64 | CRCW040260R4FKEDHP | VISHAY | 60.4R 1% | 2 |
| R82, R104, R126, R148 | NTCG104LH104JT1S | TDK | NTCG104LH104JT1S | 4 |
| R92, R94, R99, R114, R116, R121, R136, R138, R143, R158, R160, R165 | 0603WAF100KT5E | UNI-ROYAL(Uniroyal Elec) | 1R 1% | 12 |
| R93, R115, R137, R159, R226 | Not specified | UNI-ROYAL | 0.010R 1% | 5 |
| R174, R179, R180, R181, R182 | 0402WGF1000TCE | UNI-ROYAL | 100R 1% | 5 |
| R175, R176 | 0402WGF3302TCE | UNI-ROYAL(Uniroyal Elec) | 33K 1% | 2 |
| R183, R184 | WSL1206R0200FEA18 | Vishay | 0.02R 1% 0.5W | 2 |
| R189, R207, R208 | 0402WGF2003TCE | UNI-ROYAL(Uniroyal Elec) | 200K 1% | 3 |
| R190, R220 | 0402WGF5102TCE | UNI-ROYAL(Uniroyal Elec) | 51K 1% | 2 |
| R191 | AC0402FR-0722KL | YAGEO | 22K 1% | 1 |
| R195 | 0402WGF2202TCE | UNI-ROYAL(Uniroyal Elec) | 22K 1% | 1 |
| R223, R224 | CRCW04021R00FKEDC | Vishay Dale | 1R 1% | 2 |
| SW1 | TPS645-5NC60 | ROCPU | TPS645-5NC60 | 1 |
| T1, T2, T3, T4, T5, T10, T12 | BSS138LT1G | onsemi | BSS138LT1G | 7 |
| T6, T7, T8, T9 | DMN4008LFG-7 | Diodes Incorporated | DMN4008LFG-7 | 4 |
| T11 | DMPH6050SPD-13 | Diodes Incorporated | DMPH6050SPD-13 | 1 |
| USB1, USB2, USB3 | 614004134726 | Würth Elektronik | 614004134726 | 3 |
| X1 | ABM8AIG-25.000MHZ-12-2Z-T3 | ABRACON | 25MHz 12pF | 1 |

```{=latex}
\par\ifdim\dimexpr\pagegoal-\pagetotal\relax<6\baselineskip\clearpage\fi
```

#### Bottom Side (78 components)

| Designator | MPN | MFR | Value | Quantity |
| --- | --- | --- | --- | --- |
| C17, C20, C21, C30, C35, C179, C181, C186, C188 | CL05B104KB54PNC | YAGEO | 100nF 50V | 9 |
| C22, C23, C24, C34, C164, C165 | 1206B102K202NT | FH | 1nF 2kV | 6 |
| C50, C51, C75, C76, C100, C101, C125, C126 | 1206B475K500NT | FH | 4.7uF 50V | 8 |
| C61, C86, C111, C136 | GRM21BR61H106KE43L | MURATA | 10uF 50V | 4 |
| C65, C67, C90, C92, C115, C117, C140, C142 | 0402B221K500NT | FH | 220pF 50V | 8 |
| C70, C71, C95, C96, C120, C121, C145, C146 | 0402B102K500NT | FH | 1nF 50V | 8 |
| C184 | CL05B103KB5NNNC | Samsung Electro-Mechanics | 10nF 50V | 1 |
| D5, D8, D10, D12, D14 | KT-0805G | Hubei KENTO Elec | Green | 5 |
| D7 | PESD2CANFD24V-UX | Nexperia USA Inc. | PESD2CANFD24V-UX | 1 |
| F1 | 0456025.ER | Littelfuse Inc. | 0456025.ER | 1 |
| IC25 | LM4050AEM3-2.5/NOPB | Texas Instruments | LM4050AEM3-2.5/NOPB | 1 |
| IC26 | INA190A1IDCK | Texas Instruments | INA190A1IDCK | 1 |
| IC27 | LMP7701MF/NOPB | Texas Instruments | LMP7701MF/NOPB | 1 |
| R18, R19 | 0402WGF2201TCE | UNI-ROYAL(Uniroyal Elec) | 2.2K 1% | 2 |
| R33, R34, R205, R206, R214 | 0402WGF1002TCE | UNI-ROYAL | 10K 1% | 5 |
| R40, R44, R185, R186 | 1206W4F1004T5E | UNI-ROYAL | 1M 1% | 4 |
| R54 | CRCW12061M00FKEA | Uniohm | 1M 1% | 1 |
| R85, R107, R129, R151 | NTCG104LH104JT1S | TDK | NTCG104LH104JT1S | 4 |
| R196, R197 | ULR2-R002FT2 | TT ELECTRONICS / WELWYN | 0.002R 1% | 2 |
| R200, R210 | CRCW04021K00FKED | VISHAY | 1K 1% | 2 |
| R201, R202 | CRCW04021R00FKEDC | Vishay Dale | 1R 1% | 2 |
| R211 | 0402WGF1003TCE | UNI-ROYAL | 100K 1% | 1 |
| R215 | 0402WGF1502TCE | UNI-ROYAL(Uniroyal Elec) | 15K 1% | 1 |

\newpage

```{=latex}
\par\ifdim\dimexpr\pagegoal-\pagetotal\relax<6\baselineskip\clearpage\fi
```

#### Manufacturing Files

| Generated File |
| --- |
| BOM-DMT-HW-PDNM-PBOM-V100.csv |
| CPL-DMT-HW-PDNM-PBOM-V100.csv |
| GERBER-DMT-HW-PDNM-PBOM-V100.zip |
| PDNode\_DMT-HW-PDNM-MF-V100.html |
| PDNode\_DMT-HW-PDNM-MF-V100.md |
| PDNode\_DMT-HW-PDNM-MF-V100.pdf |
| assets/bottom.png |
| assets/stackup.png |
| assets/top.png |
| gerber/PDNode-Mini\_100-B\_Mask.gbs |
| gerber/PDNode-Mini\_100-B\_Silkscreen.gbo |
| gerber/PDNode-Mini\_100-Edge\_Cuts.gm1 |
| gerber/PDNode-Mini\_100-F\_Mask.gts |
| gerber/PDNode-Mini\_100-F\_Silkscreen.gto |
| gerber/PDNode-Mini\_100-L1 (SIG).gtl |
| gerber/PDNode-Mini\_100-L2 (GND).g1 |
| gerber/PDNode-Mini\_100-L3 (SIG-PWR).g2 |
| gerber/PDNode-Mini\_100-L4 (SIG-PWR).g3 |
| gerber/PDNode-Mini\_100-L5 (GND).g4 |
| gerber/PDNode-Mini\_100-L6 (SIG).gbl |
| gerber/PDNode-Mini\_100-NPTH.drl |
| gerber/PDNode-Mini\_100-PTH.drl |
| gerber/PDNode-Mini\_100-job.gbrjob |

\newpage

```{=latex}
\par\ifdim\dimexpr\pagegoal-\pagetotal\relax<6\baselineskip\clearpage\fi
```

## 3D PCB Preview

```{=latex}
\noindent\textbf{TOP}\par
\begin{center}\includegraphics[width=0.9\linewidth,height=0.32\textheight,keepaspectratio]{assets/top.png}\end{center}
```

```{=latex}
\noindent\textbf{BOTTOM}\par
\begin{center}\includegraphics[width=0.9\linewidth,height=0.32\textheight,keepaspectratio]{assets/bottom.png}\end{center}
```
