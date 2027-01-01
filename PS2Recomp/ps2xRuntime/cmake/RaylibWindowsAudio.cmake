# Replace the miniaudio 0.11.21 bundled with raylib 5.5 on Windows. It keeps writing through the old
# device buffer when Windows moves the sound to another output, and the game crashes.
file(READ "${MINIAUDIO_SOURCE_DIR}/miniaudio.h" source)
string(REPLACE "\r\n" "\n" source "${source}")

set(start [=[static ma_result ma_device_start__wasapi_nolock(ma_device* pDevice)
{
    HRESULT hr;
]=])
set(guard [=[
    /* miniaudio issue 1194: a failed reroute leaves playback without a client. */
    if (pDevice->type == ma_device_type_playback && (pDevice->wasapi.pAudioClientPlayback == NULL || pDevice->wasapi.pRenderClient == NULL)) {
        return MA_FAILED_TO_START_BACKEND_DEVICE;
    }
]=])
string(FIND "${source}" "${start}" start_pos)
if(start_pos EQUAL -1)
    message(FATAL_ERROR "Unexpected miniaudio source in ${MINIAUDIO_SOURCE_DIR}")
endif()
string(REPLACE "${start}" "${start}${guard}" source "${source}")

# Through a staging file, so that configuring again does not rebuild raylib.
file(WRITE "${CMAKE_CURRENT_BINARY_DIR}/miniaudio.h" "${source}")
configure_file("${CMAKE_CURRENT_BINARY_DIR}/miniaudio.h" "${RAYLIB_SOURCE_DIR}/src/external/miniaudio.h" COPYONLY)
