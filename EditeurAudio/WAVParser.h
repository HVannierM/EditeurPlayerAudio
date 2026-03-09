#pragma once
#include <windows.h>
#include <cstdint>
#include <fstream>
#include <string>
#include <vector>
#include <iostream>
#include <filesystem>

#pragma pack(push,1)
struct WaveFileFormatHeader {
	char ckID[4];
	uint32_t cksize;
	char WAVEID[4];
};

struct WavDataHeader {
	char subckID[4];
	uint32_t subckSize;
};
#pragma pop

class WAVParser
{
private:
	struct WaveFileFormatHeader {
		char ckID[4];
		uint32_t cksize;
		char WAVEID[4];
	};

	struct FormatChunk {
		uint16_t Format;
		uint16_t Channels;
		uint32_t SamplesPerSec;
		uint32_t AvgBytesPerSec;
		uint16_t BlockAlign;
		uint16_t BitsPerSample;
	};

public:
	WAVParser() = default;
	WAVParser(const std::string& path);
	bool Parse(const std::string& path);
	bool Reserialize(std::string& output);
	std::vector<uint8_t>& GetData();
	uint32_t GetDataSize() const { return Datasize; }
	const FormatChunk Getfmt() const { return  fm ; }
	void RecomputeDatasize() { Datasize = m_audioData.size() * sizeof(uint8_t); }

	std::filesystem::path Getfilename() { return m_filename; }

	bool Get_hasFmt() {	return _hasFmt;	}
	bool Get_hasData() { return _hasData; }


private:
	

	bool _hasFmt = false;
	bool _hasData = false;

	std::filesystem::path m_filename = "";
	FormatChunk fm{};
	std::vector<uint8_t> m_audioData;
	uint32_t Datasize;

};	

