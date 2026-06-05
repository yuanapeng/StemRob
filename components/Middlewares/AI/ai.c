#include "ai.h"

// 语音对话
void aiChatTask(void* arg)
{
	int16_t* micBuf = (int16_t *)malloc(AUDIO_BUF_SIZE * sizeof(int16_t));
	size_t recordBytes = 0;
    int16_t *tts_buf = (int16_t *)malloc(32000 * sizeof(int16_t));
    int tts_samples;

    while (1)
    {
		if (keyScan())
		{
			// 1.连接websocket
			asrWebsocketInit();
			while(!getWsConnectState());
			
			// 2.发送配置帧
			sendCfg();
			// 等待配置完成
			while(!getCfgState());

			setAllLedGreen();
			// 3.录音
			record(micBuf, &recordBytes);
			if (recordBytes)
			{
				// 4.发送音频帧
				sendAudio(micBuf, recordBytes);
				// 等待音频帧被接收
				while(!getAudioState());

				// 5. 发送结束帧
				sendEnd();
				while(!getEndState());

				callDoubaoLlm(getAsrRetText());
				while(!getLlmState());
				printf("\nllm: %s\n", getLlmText());

				// 4. TTS合成 + 喇叭播放
				// tts(reply, tts_buf, &tts_samples);
				// play(tts_buf, tts_samples);

				// 每次调完大模型，将音频数据清空
				disconnectWs();
				memset(micBuf, 0, AUDIO_BUF_SIZE * 2);
				recordBytes = 0;

				setAllLedOff();
			}
		}
		vTaskDelay(pdMS_TO_TICKS(10));
    }
}