#include "WAVParser.h"
#include "Serializer.h"


WAVParser::WAVParser(const std::string& path) : m_filename(path) {}

bool WAVParser::Parse(const std::string& path) {
	m_filename = path;
	_hasFmt = false;
	_hasData = false;
	m_audioData.clear();

	std::ifstream file(m_filename, std::ios::binary);
	if (!file) {
		std::cerr << "Can't open" << std::endl;
		return false;
	}

	// RIFF Check
	WaveFileFormatHeader RiffHdr{};
	file.read(reinterpret_cast<char*> (&RiffHdr), sizeof(RiffHdr));
	if (std::strncmp(RiffHdr.ckID, "RIFF", 4) != 0 ||
		std::strncmp(RiffHdr.WAVEID, "WAVE", 4) != 0) {
		std::cerr << "Format Fichier Non Wave\n" << std::endl;
		return false;
	}

	// Format
	while (file && (!_hasFmt || !_hasData)) {
		char chunkID[4];
		uint32_t chunksize;
		file.read(chunkID, 4);
		file.read(reinterpret_cast<char*>(&chunksize), 4);

		if (!file) break;
		if (std::strncmp(chunkID, "fmt ", 4) == 0) {
			if (chunksize < 16) {
				std::cerr << "pas possible le chunk" << std::endl;
				return false;
			}
			file.read(reinterpret_cast<char*>(&fm), 16);
			if (chunksize > 16) {
				file.seekg(chunksize - 16, std::ios::cur);
			}
			if (fm.Format != 1) {
				std::cerr << "Format non supporter" << std::endl;
				return false;
			}
			_hasFmt = true;
		}
		else if (std::strncmp(chunkID, "data", 4) == 0) {
			Datasize = chunksize;
			m_audioData.resize(chunksize);
			file.read(reinterpret_cast<char*>(m_audioData.data()), chunksize);
			_hasData = true;
		}
		else {
			file.seekg(chunksize, std::ios::cur);
		}
	}
	return _hasFmt && _hasData;
}

bool WAVParser::Reserialize(std::string& output) {
	if (!_hasFmt || !_hasData)
		return false;
	RecomputeDatasize();
	Serializer s(m_audioData.data(), Datasize , fm.Format, fm.Channels, fm.SamplesPerSec, fm.BitsPerSample);
	return s.SerializeToFile(output);
}

std::vector<uint8_t>& WAVParser::GetData() {
	return m_audioData;
}