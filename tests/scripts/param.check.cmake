# Extra check of the script case "param" (P38, T-RUN-08), included by
# run_script.cmake: the song exported after `param 1 gain 0.25` differs from
# the one before (the audio device is "(none)", so the live instrument never
# ran a block: only the export's own instance heard the change), and its
# loudest sample is about half (gain 0.5 -> 0.25).
set(before "${WORK}/before/project song.wav")
set(after "${WORK}/after/project song.wav")
foreach(f "${before}" "${after}")
    if(NOT EXISTS "${f}")
        message(FATAL_ERROR "${f} was not written")
    endif()
endforeach()
file(SHA256 "${before}" h1)
file(SHA256 "${after}" h2)
if(h1 STREQUAL h2)
    message(FATAL_ERROR "the export after param is the same as before: the change did not reach the render")
endif()
find_package(Python3 COMPONENTS Interpreter QUIET)
if(Python3_Interpreter_FOUND)
    execute_process(COMMAND "${Python3_EXECUTABLE}" -I "${setupDir}/wav_peak_ratio.py" "${after}" "${before}"
                    OUTPUT_VARIABLE ratio RESULT_VARIABLE rc OUTPUT_STRIP_TRAILING_WHITESPACE)
    if(NOT rc EQUAL 0)
        message(FATAL_ERROR "wav_peak_ratio.py failed: ${ratio}")
    endif()
    if(ratio LESS 0.45 OR ratio GREATER 0.55)
        message(FATAL_ERROR "peak after / before is ${ratio}, not about 0.5")
    endif()
    message("param: peak after / before = ${ratio}")
endif()
message("param: the export heard the change")
