#include "pch.h"
#include "Compression.h"

bool DecompressGZFile(std::vector<char>& comppressedBuffer)
{
    if (comppressedBuffer.empty()) {
        return false;
    }
    std::vector<char> output;
    z_stream stream{};
    stream.next_in = (Bytef*)comppressedBuffer.data();
    stream.avail_in = (uInt)comppressedBuffer.size();

    if (inflateInit2(&stream, MAX_WBITS + 16) != Z_OK) {
        return false;
    }

    char buffer[16384];
    int result = Z_OK;
    while (result == Z_OK) {
        stream.next_out = (Bytef*)buffer;
        stream.avail_out = sizeof(buffer);
        result = inflate(&stream, Z_NO_FLUSH);
        size_t bytesRead = sizeof(buffer) - stream.avail_out;
        output.insert(output.end(), buffer, buffer + bytesRead);
    }
    inflateEnd(&stream);
    comppressedBuffer.swap(output);
    return result == Z_STREAM_END;
}

