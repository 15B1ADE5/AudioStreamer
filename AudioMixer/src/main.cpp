#include <core/Audio.h>
#include <core/CircularBuffer.h>
#include <backends/Dummy.h>
#include <backends/TSCodec.h>

#include <cstddef>
#include <units/DummyDSP.h>
#include <units/MyMixer.h>

#include <memory>
#include <unistd.h>
#include <vector>
#include <stdio.h>

#include <chrono>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <ctime>
#include <exception>
#include <fstream>
#include <string>


using namespace audio;


/*
// Settings
using SampleT = s32;

Config config(
	sample_rate_48kHz,
	SampleType::S32,
	4,
	256
);



class MixerExample
{
private:
	Config cfg = config;

//	std::unique_ptr<DummySource<SampleT>> src0;
//	std::unique_ptr<DummySource<SampleT>> src1;
//	std::unique_ptr<DummySource<SampleT>> src2;
	
	std::unique_ptr<DummySource<SampleT>> dummy_src;
	
	std::unique_ptr<TSCodecSource<SampleT>> src0;
	std::unique_ptr<TSCodecSource<SampleT>> src1;
	std::unique_ptr<TSCodecSource<SampleT>> src2;

	std::unique_ptr<MyMixer<SampleT>> dsp;

	std::unique_ptr<TSCodecSink<SampleT>> dst;

public:
	MixerExample()
	{
		// Pipes
		auto pipe_dummy_src_dsp = std::make_shared<CircularBuffer<SampleT>>(cfg);
		auto pipe_dummy_src_dsp_in = std::make_unique<CircularBufferIn<SampleT>>(pipe_dummy_src_dsp);
		auto pipe_dummy_src_dsp_out = std::make_unique<CircularBufferOut<SampleT>>(pipe_dummy_src_dsp);

		auto pipe_src0_dsp = std::make_shared<CircularBuffer<SampleT>>(cfg);
		auto pipe_src0_dsp_in = std::make_unique<CircularBufferIn<SampleT>>(pipe_src0_dsp);
		auto pipe_src0_dsp_out = std::make_unique<CircularBufferOut<SampleT>>(pipe_src0_dsp);

		auto pipe_src1_dsp = std::make_shared<CircularBuffer<SampleT>>(cfg);
		auto pipe_src1_dsp_in = std::make_unique<CircularBufferIn<SampleT>>(pipe_src1_dsp);
		auto pipe_src1_dsp_out = std::make_unique<CircularBufferOut<SampleT>>(pipe_src1_dsp);

		auto pipe_src2_dsp = std::make_shared<CircularBuffer<SampleT>>(cfg);
		auto pipe_src2_dsp_in = std::make_unique<CircularBufferIn<SampleT>>(pipe_src2_dsp);
		auto pipe_src2_dsp_out = std::make_unique<CircularBufferOut<SampleT>>(pipe_src2_dsp);

		auto pipe_dsp_dst = std::make_shared<CircularBuffer<SampleT>>(cfg);
		auto pipe_dsp_dst_in = std::make_unique<CircularBufferIn<SampleT>>(pipe_dsp_dst);
		auto pipe_dsp_dst_out = std::make_unique<CircularBufferOut<SampleT>>(pipe_dsp_dst);

		// Sources
		//src0 = std::make_unique<DummySource<SampleT>>("Source_0", cfg, std::move(pipe_src0_dsp_in) );
		//src1 = std::make_unique<DummySource<SampleT>>("Source_1", cfg, std::move(pipe_src1_dsp_in) );
		//src2 = std::make_unique<DummySource<SampleT>>("Source_2", cfg, std::move(pipe_src2_dsp_in) );
		
		dummy_src = std::make_unique<DummySource<SampleT>>(
			"Dummy_Source",
			cfg,
			std::move(pipe_dummy_src_dsp_in),
//			0x15B1ADE5,
			0x0,
			50'000
		);
		
		src0 = std::make_unique<TSCodecSource<SampleT>>(
			"Source_0_TSCodec",
			cfg,
			std::move(pipe_src0_dsp_in),
			TS(0xBADC0DEC, 0x0000BEEF),
			"/tmp/out.bin"
			// ".tmp/in_s32_1.bin"
		);
		src1 = std::make_unique<TSCodecSource<SampleT>>(
			"Source_1_TSCodec",
			cfg,
			std::move(pipe_src1_dsp_in),
			TS(0xBADC0DEC, 0x0000BEEF),
			".tmp/in_s32_2.bin"
		);
		src2 = std::make_unique<TSCodecSource<SampleT>>(
			"Source_2_TSCodec",
			cfg,
			std::move(pipe_src2_dsp_in),
			TS(0xBADC0DEC, 0x0000BEEF),
			".tmp/in_s32_3.bin"
		);

		// DSP
		std::vector<std::unique_ptr<CircularBufferOut<SampleT>>> dsp_inputs;
		dsp_inputs.emplace_back(std::move(pipe_src0_dsp_out) );
//		dsp_inputs.emplace_back(std::move(pipe_src1_dsp_out) );
//		dsp_inputs.emplace_back(std::move(pipe_src2_dsp_out) );
		dsp_inputs.emplace_back(std::move(pipe_dummy_src_dsp_out) );

		std::vector<std::unique_ptr<CircularBufferIn<SampleT>>> dsp_outputs;
		dsp_outputs.emplace_back(std::move(pipe_dsp_dst_in) );

		dsp = std::make_unique<MyMixer<SampleT>>("MyMixer", cfg, dsp_inputs, dsp_outputs);

		// Output Sink
		dst = std::make_unique<TSCodecSink<SampleT>>(
			"BadSink",
			cfg,
			std::move(pipe_dsp_dst_out),
			TS(0xBADC0DEC, 0x0000BEEF),
			"/tmp/out2.bin",
			cfg,
			TS(0xBADC0DEC, 0x0000BEEF)
		);
	}

	void start()
	{
		dummy_src->start();
		src0->start();
//		src1->start();
//		src2->start();
		dsp->start();
		dst->start();
	}

	void stop()
	{
		dummy_src->stopSource();
		src0->stopSource();
		src1->stopSource();
		src2->stopSource();
	
		dst->join_thread();
		dsp->join_thread();
		src0->join_thread();
		src1->join_thread();
		src2->join_thread();
		dummy_src->join_thread();
	}

	size_t inputCount()
	{
		return dsp->inputsCount();
	}

	size_t outputCount()
	{
		return dsp->outputsCount();
	}

	float getInputGain(size_t index)
	{
		return dsp->getInputGain(index);
	}

	float getOutputGain(size_t index)
	{
		return dsp->getOutputGain(index);
	}

	void setInputGain(size_t index, float gain)
	{
		return dsp->setInputGain(index, gain);
	}

	void setOutputGain(size_t index, float gain)
	{
		return dsp->setOutputGain(index, gain);
	}
};*/
//-----------------------------------------------------------------------------------------------

template<typename SampleT>
struct Pipe
{
	std::unique_ptr<CircularBufferIn<SampleT>> in;
	std::unique_ptr<CircularBufferOut<SampleT>> out;
};

template<typename SampleT>
Pipe<SampleT> makePipe(const Config& cfg)
{
	auto buffer = std::make_shared<CircularBuffer<SampleT>>(cfg);

	return Pipe{
		.in = std::make_unique<CircularBufferIn<SampleT>>(buffer),
		.out = std::make_unique<CircularBufferOut<SampleT>>(buffer)
	};
}


template<typename SampleT>
class MixerExample
{
private:
	Config cfg_;

	std::vector<std::unique_ptr<Source<SampleT>>> sources_;
	std::vector<std::unique_ptr<Sink<SampleT>>> sinks_;

	std::vector<std::unique_ptr<CircularBufferOut<SampleT>>> mixer_inputs_;
	std::vector<std::unique_ptr<CircularBufferIn<SampleT>>> mixer_outputs_;

	std::unique_ptr<MyMixer<SampleT>> mixer_;
	bool started_ = false;


public:
	explicit MixerExample(const Config& cfg)
		: cfg_(cfg)
	{}

	void addTSCodecInput(
		const std::string& name,
		const std::string& file_path,
		const TS ts_sync,
		const SampleT fallback_sample = SampleT{})
	{
		auto pipe = makePipe<SampleT>(cfg_);
		auto source = std::make_unique<TSCodecSource<SampleT>>(
			name,
			cfg_,
			std::move(pipe.in),
			ts_sync,
			file_path,
			fallback_sample);

		sources_.emplace_back(std::move(source));
		mixer_inputs_.emplace_back(std::move(pipe.out));
	}

	void addDummyInput(
		const std::string& name,
		const SampleT sample = SampleT{},
		const std::uint32_t block_processing_delay_us = 0)
	{
		auto pipe = makePipe<SampleT>(cfg_);
		auto source = std::make_unique<DummySource<SampleT>>(
			name,
			cfg_,
			std::move(pipe.in),
			sample,
			block_processing_delay_us
		);

		sources_.emplace_back(std::move(source));
		mixer_inputs_.emplace_back(std::move(pipe.out));
	}

	void addTSCodecOutput(
		const std::string& name,
		const std::string& file_path,
		const TS input_ts_sync,
		const Config& output_cfg,
		const TS output_ts_start,
		const TSCodecRevision revision = TSCodecRevision::Auto,
		const SampleT fallback_sample = SampleT{})
	{
		auto pipe = makePipe<SampleT>(cfg_);
		auto sink = std::make_unique<TSCodecSink<SampleT>>(
			name,
			cfg_,
			std::move(pipe.out),
			input_ts_sync,
			file_path,
			output_cfg,
			output_ts_start,
			revision,
			fallback_sample
		);

		mixer_outputs_.emplace_back(std::move(pipe.in));
		sinks_.emplace_back(std::move(sink));
	}

	void addDummyOutput(const std::string& name)
	{


		auto pipe = makePipe<SampleT>(cfg_);
		auto sink = std::make_unique<DummySink<SampleT>>(
			name,
			cfg_,
			std::move(pipe.out)
		);

		mixer_outputs_.emplace_back(std::move(pipe.in));
		sinks_.emplace_back(std::move(sink));
	}

	void build()
	{
		mixer_ = std::make_unique<MyMixer<SampleT>>(
			"MyMixer",
			cfg_,
			mixer_inputs_,
			mixer_outputs_);
	}

	void start()
	{
		if (started_)
		{
			throw std::logic_error("MixerExample is already started");
		}

		// Start consumers first, then the mixer, then producers.
		for (auto& sink : sinks_)
		{
			sink->start();
		}
		mixer_->start();
		for (auto& source : sources_)
		{
			source->start();
		}

		started_ = true;
	}

	void stop()
	{
		if (!started_)
		{
			return;
		}

		// Keep DSP and sinks running while sources publish their final blocks.
		for (auto& source : sources_)
		{
			source->stopSource();
		}
		for (auto& source : sources_)
		{
			source->join_thread();
		}

		// The mixer and sinks finish when end-of-stream propagates downstream.
		mixer_->join_thread();
		for (auto& sink : sinks_)
		{
			sink->join_thread();
		}

		started_ = false;
	}

	std::size_t inputCount()
	{
		return mixer_->inputsCount();
	}

	std::size_t outputCount()
	{
		return mixer_->outputsCount();
	}

	float getInputGain(const std::size_t index)
	{
		return mixer_->getInputGain(index);
	}

	float getOutputGain(const std::size_t index)
	{
		return mixer_->getOutputGain(index);
	}

	void setInputGain(const std::size_t index, const float gain)
	{
		mixer_->setInputGain(index, gain);
	}

	void setOutputGain(const std::size_t index, const float gain)
	{
		mixer_->setOutputGain(index, gain);
	}
};

//-----------------------------------------------------------------------------------------------

static std::string timestampNow()
{
	using namespace std::chrono;

	const auto now = system_clock::now();
	const auto ms = duration_cast<milliseconds>(now.time_since_epoch()).count() % 1000;

	const std::time_t time = system_clock::to_time_t(now);

	std::tm tm{};

	localtime_r(&time, &tm);

	char date[32];
	std::strftime(date, sizeof(date), "%Y-%m-%dT%H:%M:%S", &tm);

	char result[40];
	std::snprintf(
		result,
		sizeof(result),
		"%s.%03lld",
		date,
		static_cast<long long>(ms)
	);

	return result;
}

static void discardLine()
{
	int c;
	while ((c = std::getchar()) != '\n' && c != EOF)
	{}
}

static void printHelp()
{
	std::printf(
		"\nCommands:\n"
		"  start                         Start mixer\n"
		"  stop                          Stop mixer\n"
		"  get inputs                    Get input count\n"
		"  get outputs                   Get output count\n"
		"  get input <index>             Get input volume\n"
		"  get output <index>            Get output volume\n"
		"  set input <index> <0-100>     Set input volume\n"
		"  set output <index> <0-100>    Set output volume\n"
		"  help                          Show help\n"
		"  quit                          Exit\n\n"
		"Feed indices are zero-based.\n\n");
}

template<typename Mixer>
int runCli(Mixer& mixer)
{
	std::ofstream log("volume_changes.log", std::ios::app);

	if (!log.is_open()) {
		std::fprintf(stderr, "Error: cannot open volume_changes.log\n");
		return 1;
	}

	char command[32];
	char target[32];

	printHelp();

	while (true) {
		std::printf("> ");
		std::fflush(stdout);

		if (std::scanf("%31s", command) != 1)
		{
			break;
		}

		if (std::strcmp(command, "quit") == 0 || std::strcmp(command, "exit") == 0)
		{
			discardLine();
			mixer.stop();
			break;
		}

		if (std::strcmp(command, "help") == 0)
		{
			discardLine();
			printHelp();
			continue;
		}

		try {
			if (std::strcmp(command, "start") == 0)
			{
				discardLine();
				mixer.start();
				std::printf("Mixer started.\n");
				continue;
			}

			if (std::strcmp(command, "stop") == 0)
			{
				discardLine();
				mixer.stop();
				std::printf("Mixer stopped.\n");
				continue;
			}

			const bool setting = std::strcmp(command, "set") == 0;
			const bool getting = std::strcmp(command, "get") == 0;

			if (!setting && !getting)
			{
				discardLine();
				std::printf("Unknown command. Type 'help'.\n");
				continue;
			}

			if (std::scanf("%31s", target) != 1)
			{
				discardLine();
				std::printf("Invalid command.\n");
				continue;
			}

			if (getting && std::strcmp(target, "inputs") == 0)
			{
				discardLine();
				std::printf("Inputs: %zu\n", mixer.inputCount());
				continue;
			}

			if (getting && std::strcmp(target, "outputs") == 0)
			{
				discardLine();
				std::printf("Outputs: %zu\n", mixer.outputCount());
				continue;
			}

			const bool isInput = std::strcmp(target, "input") == 0;
			const bool isOutput = std::strcmp(target, "output") == 0;

			if (!isInput && !isOutput) {
				discardLine();
				std::printf("Expected input, output, inputs, or outputs.\n");
				continue;
			}

			std::size_t index{};

			if (std::scanf("%zu", &index) != 1)
			{
				discardLine();
				std::printf("Invalid feed index.\n");
				continue;
			}

			int requestedVolume = 0;

			if (setting && std::scanf("%d", &requestedVolume) != 1)
			{
				discardLine();
				std::printf("Invalid volume.\n");
				continue;
			}

			discardLine();

			const std::size_t count = isInput
				? mixer.inputCount()
				: mixer.outputCount();

			if (index >= count) {
				std::printf(
					"Invalid %s index. Available count: %zu.\n",
					isInput ? "input" : "output",
					count);
				continue;
			}

			if (!setting) {
				const float gain = isInput
					? mixer.getInputGain(index)
					: mixer.getOutputGain(index);

				const int percent = static_cast<int>(
					std::lround(gain * 100.0f));

				std::printf(
					"%s %zu volume: %d%%\n",
					isInput ? "Input" : "Output",
					index,
					percent);
				continue;
			}

			if (requestedVolume < 0 || requestedVolume > 100) {
				std::printf("Volume must be between 0 and 100.\n");
				continue;
			}

			const float newGain =
				static_cast<float>(requestedVolume) / 100.0f;

			const float oldGain = isInput
				? mixer.getInputGain(index)
				: mixer.getOutputGain(index);

			if (oldGain == newGain) {
				std::printf(
					"%s %zu is already at %d%%.\n",
					isInput ? "Input" : "Output",
					index,
					requestedVolume);
				continue;
			}

			if (isInput) {
				mixer.setInputGain(index, newGain);
			} else {
				mixer.setOutputGain(index, newGain);
			}

			log << timestampNow() << ' '
				<< (isInput ? 'I' : 'O') << ' '
				<< index << ' '
				<< requestedVolume << '\n';
			log.flush();

			if (!log) {
				std::fprintf(stderr, "Error: failed to write volume log\n");
			}

			std::printf(
				"%s %zu volume set to %d%%.\n",
				isInput ? "Input" : "Output",
				index,
				requestedVolume);
		}
		catch (const std::exception& e) {
			std::printf("Error: %s\n", e.what());
		}
		catch (...) {
			std::printf("Error: unknown exception\n");
		}
	}

	std::printf("Exiting.\n");
	return 0;
}

using SampleT = s32;

int main()
{
	Config config(
		sample_rate_48kHz,
		SampleType::S32,
		4,
		256
	);

	const TS sync_ts(0xBADC0DEC, 0x0000BEEF);

	MixerExample<SampleT> mixer(config);
	
	mixer.addTSCodecInput("Source_0_TSCodec", "/tmp/out.bin", sync_ts);
	
	// Add more inputs with the same call; each gets its own pipe and gain control.
	// mixer.addTSCodecInput("Source_1_TSCodec", ".tmp/in_s32_2.bin", sync_ts);
	// mixer.addTSCodecInput("Source_2_TSCodec", ".tmp/in_s32_3.bin", sync_ts);
	mixer.addDummyInput("Dummy_Source", SampleT{0}, 50'000);
	
	mixer.addTSCodecOutput("BadSink", "/tmp/out2.bin", sync_ts, config, sync_ts);
	
	mixer.build();

	return runCli(mixer);
}
