/* CE import. Callers validate positive rates and interleaved 16-bit mono
or stereo buffers with frames input and count output frames. */
void ce_resample_sinc(const short *input, int frames, int channels, int rate,
	short *output, int count, int output_channels, int wanted);
