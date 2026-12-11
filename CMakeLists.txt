cmake_minimum_required(VERSION 3.20)

project(
	futbol
	LANGUAGES    C ASM
	VERSION      0.1.0
	DESCRIPTION  "Futbol PS1"
)

psn00bsdk_add_executable(futbol GPREL main.c)

# Genera futbol.bin + futbol.cue (lo que lee bien PCSX-ReARMed)
psn00bsdk_add_cd_image(
	iso futbol iso.xml
	DEPENDS futbol system.cnf
)
