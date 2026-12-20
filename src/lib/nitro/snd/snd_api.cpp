#include "base_types.h"
#include "nitro/snd/snd_alarms.h"
#include "nitro/snd/snd_commands.h"
#include "nitro/snd/snd_api.h"

#define SND_PARAM_SIZE_16 2

extern "C" {
#define SND_CMD_START_SEQ 0x00
#define SND_CMD_STOP_SEQ 0x01
#define SND_CMD_PAUSE_SEQ 0x02
#define SND_CMD_PLAYER_PARAM 0x03
#define SND_CMD_TRACK_PARAM 0x04
#define SND_CMD_MUTE_TRACK 0x05
#define SND_CMD_START_TIMER 0x09
#define SND_CMD_STOP_TIMER 0x0a
#define SND_CMD_SETUP_CHANNEL_PCM 0x0b
#define SND_CMD_SETUP_CAPTURE 0x0e
#define SND_CMD_SETUP_ALARM 0x0f
#define SND_CMD_CHANNEL_VOLUME 0x11
#define SND_CMD_SURROUND_DECAY 0x13
#define SND_CMD_OUTPUT_SELECTOR 0x15
#define SND_CMD_LOCK_CHANNEL 0x16
#define SND_CMD_UNLOCK_CHANNEL 0x17
#define SND_CMD_INVALIDATE_SEQ 0x1b
#define SND_CMD_INVALIDATE_BANK 0x1c
#define SND_CMD_INVALIDATE_WAVE 0x1d

#define SND_CMD_FLAG_BLOCK 0x1
#define SND_ALARM_COUNT 8

#define SND_PLAYER_PRIO 0x04
#define SND_PLAYER_EXT_FADER 0x06
#define SND_PLAYER_TEMPO_RATIO 0x1a
#define SND_TRACK_EXT_PAN 0x09
#define SND_TRACK_EXT_FADER 0x0a
#define SND_TRACK_EXT_PITCH 0x0c
#define SND_TRACK_MOD_SPEED 0x19
#define SND_TRACK_MOD_DEPTH 0x1a

struct SNDBankData;

SNDCommand* SND_AllocCommand(u32 flags);
void SND_PushCommand(SNDCommand* command);
void SNDi_IncAlarmId(u32 idx);
u8 SNDi_SetAlarmHandler(u32 idx, SNDAlarmCallback cb, void* data);

void push_command_impl(s32 id, u32 par1, u32 par2, u32 par3, u32 par4);
void SNDi_SetPlayerParam(s32 player, u32 offset, u32 data, s32 size);
void SNDi_SetTrackParam(s32 player, u32 track_bit_mask, u32 offset, u32 data, s32 size);

void SND_StartSeq(s32 player, const void* seq_base_ptr, u32 seq_offset, SNDBankData* bank_data)
{
    push_command_impl(SND_CMD_START_SEQ, player, (u32)seq_base_ptr, seq_offset, (u32)bank_data);
}

void SND_StopSeq(s32 player)
{
    push_command_impl(SND_CMD_STOP_SEQ, player, 0, 0, 0);
}

void SND_PauseSeq(s32 player, int flag)
{
    push_command_impl(SND_CMD_PAUSE_SEQ, player, flag, 0, 0);
}

void SND_SetPlayerTempoRatio(s32 player, s32 ratio)
{
    SNDi_SetPlayerParam(player, SND_PLAYER_TEMPO_RATIO, ratio, SND_PARAM_SIZE_16);
}

void SND_SetPlayerVolume(s32 player, s32 volume)
{
    SNDi_SetPlayerParam(player, SND_PLAYER_EXT_FADER, volume, SND_PARAM_SIZE_16);
}

void SND_SetPlayerChannelPriority(s32 player, s32 prio)
{
    SNDi_SetPlayerParam(player, SND_PLAYER_PRIO, prio, 1);
}

void SND_SetTrackVolume(s32 player, u32 track_bit_mask, s32 volume)
{
    SNDi_SetTrackParam(player, track_bit_mask, SND_TRACK_EXT_FADER, volume, SND_PARAM_SIZE_16);
}

void SND_SetTrackPitch(s32 player, u32 track_bit_mask, s32 pitch)
{
    SNDi_SetTrackParam(player, track_bit_mask, SND_TRACK_EXT_PITCH, pitch, SND_PARAM_SIZE_16);
}

void SND_SetTrackPan(s32 player, u32 track_bit_mask, s32 pan)
{
    SNDi_SetTrackParam(player, track_bit_mask, SND_TRACK_EXT_PAN, pan, 1);
}

void SND_SetTrackModDepth(s32 player, u32 track_bit_mask, s32 depth)
{
    SNDi_SetTrackParam(player, track_bit_mask, SND_TRACK_MOD_DEPTH, depth, 1);
}

void SND_SetTrackModSpeed(s32 player, u32 track_bit_mask, s32 speed)
{
    SNDi_SetTrackParam(player, track_bit_mask, SND_TRACK_MOD_SPEED, speed, 1);
}

void SND_StartTimer(u32 chn_bit_mask, u32 cap_bit_mask, u32 alarm_bit_mask, u32 flags)
{
    push_command_impl(SND_CMD_START_TIMER, chn_bit_mask, cap_bit_mask, alarm_bit_mask, flags);
}

void SND_StopTimer(u32 chn_bit_mask, u32 cap_bit_mask, u32 alarm_bit_mask, u32 flags)
{
    s32 i = 0;
    u32 pending_mask = alarm_bit_mask;

    while (i < SND_ALARM_COUNT && pending_mask != 0) {
        if (pending_mask & 1)
            SNDi_IncAlarmId(i);
        i++;
        pending_mask >>= 1;
    }

    push_command_impl(SND_CMD_STOP_TIMER, chn_bit_mask, cap_bit_mask, alarm_bit_mask, flags);
}

void SND_SetupCapture(s32 capture, s32 format, void* bufferPtr, u32 length, int loop_flag, s32 in, s32 out)
{
    push_command_impl(
            SND_CMD_SETUP_CAPTURE,
            (u32)bufferPtr,
            length,
            (u32)((capture << 31) | (format << 30) | (loop_flag << 29) | (in << 28) | (out << 27)),
            0
    );
}

void SND_SetupAlarm(s32 alarm, u32 tick, u32 period, SNDAlarmCallback cb, void* userData)
{
    push_command_impl(SND_CMD_SETUP_ALARM, alarm, tick, period, SNDi_SetAlarmHandler(alarm, cb, userData));
}

void SND_SetTrackMute(s32 player, u32 track_bit_mask, int flag)
{
    push_command_impl(SND_CMD_MUTE_TRACK, player, track_bit_mask, flag, 0);
}

void SND_LockChannel(u32 chn_bit_mask, u32 flags)
{
    push_command_impl(SND_CMD_LOCK_CHANNEL, chn_bit_mask, flags, 0, 0);
}

void SND_UnlockChannel(u32 chn_bit_mask, u32 flags)
{
    push_command_impl(SND_CMD_UNLOCK_CHANNEL, chn_bit_mask, flags, 0, 0);
}

void SND_SetChannelVolume(u32 chn_bit_mask, s32 volume, s32 chn_data_shift)
{
    push_command_impl(SND_CMD_CHANNEL_VOLUME, chn_bit_mask, volume, chn_data_shift, 0);
}

void SND_SetupChannelPcm(
        s32 chn,
        s32 wave_format,
        const void* data_addr,
        s32 loop_mode,
        s32 loop_start,
        s32 data_len,
        s32 volume,
        s32 chn_data_shift,
        s32 timer,
        s32 pan
)
{
    push_command_impl(
            SND_CMD_SETUP_CHANNEL_PCM,
            (u32)(chn | (timer << 16)),
            (u32)data_addr,
            (u32)((volume << 24) | (chn_data_shift << 22) | data_len),
            (u32)((loop_mode << 26) | (wave_format << 24) | (pan << 16) | loop_start)
    );
}

void SND_InvalidateSeqData(const void* start, const void* end)
{
    push_command_impl(SND_CMD_INVALIDATE_SEQ, (u32)start, (u32)end, 0, 0);
}

void SND_InvalidateBankData(const void* start, const void* end)
{
    push_command_impl(SND_CMD_INVALIDATE_BANK, (u32)start, (u32)end, 0, 0);
}

void SND_InvalidateWaveData(const void* start, const void* end)
{
    push_command_impl(SND_CMD_INVALIDATE_WAVE, (u32)start, (u32)end, 0, 0);
}

void SND_SetOutputSelector(s32 left, s32 right, s32 channel1, s32 channel3)
{
    push_command_impl(SND_CMD_OUTPUT_SELECTOR, left, right, channel1, channel3);
}

void SNDi_SetPlayerParam(s32 player, u32 offset, u32 data, s32 size)
{
    push_command_impl(SND_CMD_PLAYER_PARAM, player, offset, data, size);
}

void SNDi_SetTrackParam(s32 player, u32 track_bit_mask, u32 offset, u32 data, s32 size)
{
    push_command_impl(SND_CMD_TRACK_PARAM, (u32)(player | (size << 24)), track_bit_mask, offset, data);
}

void SNDi_SetSurroundDecay(s32 decay)
{
    push_command_impl(SND_CMD_SURROUND_DECAY, decay, 0, 0, 0);
}

void push_command_impl(s32 id, u32 par1, u32 par2, u32 par3, u32 par4)
{
    SNDCommand* command = SND_AllocCommand(SND_CMD_FLAG_BLOCK);
    if (command == 0)
        return;

    command->id = id;
    command->arg[0] = par1;
    command->arg[1] = par2;
    command->arg[2] = par3;
    command->arg[3] = par4;
    SND_PushCommand(command);
}
}
