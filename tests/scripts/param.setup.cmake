# Setup of the script case "param" (P38, T-RUN-08), included by run_script.cmake:
# the MIDI track gets a take (two notes) for Export audio, and an audio track
# (track 2) to refuse.
file(MAKE_DIRECTORY "${WORK}/project/takes/take-20261121-120000")
file(COPY_FILE "${setupDir}/exportaudio-keys.mid" "${WORK}/project/takes/take-20261121-120000/01-Keys.mid")
file(WRITE "${WORK}/project/project.json"
"{\"format\": \"mini-daw project\", \"version\": 1, \"sampleRate\": 48000, \"tracks\": [
  {\"number\": 1, \"name\": \"Keys\", \"kind\": \"midi\", \"midiInput\": \"\", \"midiChannel\": 0,
   \"midiOutput\": \"\", \"armed\": false, \"volumeDb\": 0, \"mute\": false, \"solo\": false,
   \"take\": \"takes/take-20261121-120000/01-Keys.mid\", \"takeStart\": 0},
  {\"number\": 2, \"name\": \"Vocal\", \"kind\": \"audio\", \"armed\": false, \"volumeDb\": 0, \"mute\": false,
   \"solo\": false, \"take\": \"\", \"takeStart\": 0}]}
")
