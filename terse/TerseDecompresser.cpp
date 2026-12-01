// Hacks to build without zlib - MAL Nov. 18 26

#include "TerseDecompresser.h"
#include "Constants.h"
#include "NonSpackDecompresser.h"
#include "SpackDecompresser.h"

#include <algorithm>
#include <stdexcept>

std::unique_ptr< TerseDecompresser > TerseDecompresser::create(std::istream &inputStream, std::ostream &outputStream,
                                                               const DecompresserOptions &options)
{
  TerseHeader header = TerseHeader::parseHeader(inputStream);
  if (header.spackFlag)
  {
    return std::make_unique< SpackDecompresser >(inputStream, outputStream, header, options);
  }
  else
  {
    return std::make_unique< NonSpackDecompresser >(inputStream, outputStream, header, options);
  }
}

TerseDecompresser::~TerseDecompresser() = default;

TerseDecompresser::TerseDecompresser(std::istream &in, std::ostream &out, const TerseHeader &header, const DecompresserOptions &options)
    // Native mode files have no host records: never convert them.
    : header_(header), options_{options.textMode && header.versionFlag != 0x01},
      recordLimit_(header.variableFlag || header.versionFlag == 0x01 ? Tersedecompress::MAXRECORD
                                                                     : header.recordLength),
      inputStream_(in), outputStream_(out)
{
  blockReader_ = std::make_unique< TerseBlockReader >(inputStream_);
  // Reserve the record buffer up front, but don't trust a huge record length from the header.
  record_.reserve(std::min(recordLimit_, Tersedecompress::MAXRECORD));
}

void TerseDecompresser::putChar(int x)
{
  if (x == 0)
  {
    if (options_.textMode && header_.variableFlag)
    {
       endRecord();
    }
  }
  else if (x == Tersedecompress::RECORDMARK)
  {
    if (header_.variableFlag)
    {
      endRecord();
    }
  }
  else
  {
    if (x < 1 || x > 256)
    {
      throw std::runtime_error("Invalid literal in decompressed record");
    }
    if (record_.size() >= recordLimit_)
    {
      throw std::runtime_error("Record size exceeds expected maximum. File may be corrupted or not a valid Terse file.");
    }
    record_.push_back(options_.textMode ? static_cast< char >(Tersedecompress::EbcToAsc[x - 1])
                                        : static_cast< char >(x - 1));
    if (header_.variableFlag != true && record_.size() == recordLimit_)
    {
      endRecord();
    }
  }
}

void TerseDecompresser::endRecord()
{
  if (header_.variableFlag && !options_.textMode)
  {
    // Write a 4-byte Record Descriptor Word (RDW)
    // RDW = (record_.size() + 4) in high-order 2 bytes + low-order 2 bytes
    size_t lengthWithRDW = record_.size() + 4;
    // For MVS VB:
    //   bytes[0..1] = (16-bit) length of record
    //   bytes[2..3] = reserved (usually zero)
    unsigned char rdw[4];
    rdw[0] = static_cast< unsigned char >((lengthWithRDW >> 8) & 0xFF); // high-order length byte
    rdw[1] = static_cast< unsigned char >(lengthWithRDW & 0xFF);        // low-order length byte
    rdw[2] = 0x00;
    rdw[3] = 0x00;
    writeBytes(reinterpret_cast< const char * >(rdw), 4);
  }
  writeBytes(record_.data(), record_.size());
  if (options_.textMode)
  {
    writeBytes(&Tersedecompress::LINEFEED, 1);
  }
  record_.clear();
}

void TerseDecompresser::writeBytes(const char *data, size_t size)
{
  if (size == 0)
  {
    return;
  }
  else
  {
    outputStream_.write(data, size);
  }
  if (!outputStream_)
  {
    throw std::runtime_error("Unable to write decompressed output");
  }
}

void TerseDecompresser::close() 
{
  if (!record_.empty() || (options_.textMode && header_.variableFlag))
  {
    endRecord();
  }
  outputStream_.flush();
  if (!outputStream_)
  {
    throw std::runtime_error("Unable to flush decompressed output");
  }
}
