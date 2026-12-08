#include "storage/ZipArchiveTransaction.hpp"

namespace vnvg::storage {

ZipArchiveTransaction::ZipArchiveTransaction(const std::filesystem::path aPath)
    : mPath(aPath) {}

ZipArchiveTransaction::~ZipArchiveTransaction() { this->close(); }

ZipArchiveError ZipArchiveTransaction::close() {
  if (this->mpHandle) {
    zip_close(this->mpHandle);
    this->mpHandle = nullptr;
  }

  this->mState = ZipArchiveState::CLOSED;
  return ZipArchiveError::NONE;
}

ZipArchiveError ZipArchiveTransaction::connect(const ZipArchiveMode aMode) {

  switch (aMode) {
  case ZipArchiveMode::READ:
    if (this->mState != ZipArchiveState::CLOSED) {
      break;
    }

    this->mpHandle =
        zip_open(this->mPath.string().c_str(), ZIP_DEFAULT_COMPRESSION_LEVEL,
                 ZipArchiveMode::READ);
    if (!this->mpHandle) {
      return ZipArchiveError::UNKNOWN;
    }
    this->mState = ZipArchiveState::READ_ONLY;
    break;

  case ZipArchiveMode::APPEND:
    if (this->mState == ZipArchiveState::READ_WRITE) {
      break;
    }

    this->close();
    this->mpHandle =
        zip_open(this->mPath.string().c_str(), ZIP_DEFAULT_COMPRESSION_LEVEL,
                 ZipArchiveMode::APPEND);
    if (!this->mpHandle) {
      return ZipArchiveError::UNKNOWN;
    }
    this->mState = ZipArchiveState::READ_WRITE;
    break;

  case ZipArchiveMode::WRITE:
    this->close();
    this->mpHandle =
        zip_open(this->mPath.string().c_str(), ZIP_DEFAULT_COMPRESSION_LEVEL,
                 ZipArchiveMode::WRITE);
    if (!this->mpHandle) {
      return ZipArchiveError::UNKNOWN;
    }
    this->mState = ZipArchiveState::READ_WRITE;
    break;
  }

  return ZipArchiveError::NONE;
}

ZipArchiveError
ZipArchiveTransaction::readEntry(const std::string &arEntryKey,
                                 std::stringstream &out_stream) {

  // ensure we are connected in read mode
  ZipArchiveError err = this->connect(ZipArchiveMode::READ);
  if (err != ZipArchiveError::NONE) {
    return err;
  }

  if (zip_entry_open(this->mpHandle, arEntryKey.c_str()) < 0) {
    return ZipArchiveError::ENTRY_READ_FAILED;
  }

  void *buf = nullptr;
  size_t bufsize = 0;
  ssize_t read_bytes = zip_entry_read(this->mpHandle, &buf, &bufsize);
  if (read_bytes < 0 || !buf) {
    zip_entry_close(this->mpHandle);
    return ZipArchiveError::ENTRY_READ_FAILED;
  }

  out_stream.str(std::string(static_cast<const char *>(buf),
                             static_cast<size_t>(read_bytes)));
  out_stream.clear();                 // Reset eofbit / failbit flags
  out_stream.seekg(0, std::ios::beg); // Reset read pointer to the beginning

  // Free heap memory allocated by zip_entry_read
  free(buf);

  zip_entry_close(this->mpHandle);

  return ZipArchiveError::NONE;
}

ZipArchiveError ZipArchiveTransaction::writeEntry(const std::string &arEntryKey,
                                                  const void *apBuffer,
                                                  std::size_t aSize) {
  // ensure we are connected in write mode
  ZipArchiveError err = this->connect(ZipArchiveMode::WRITE);
  if (err != ZipArchiveError::NONE) {
    return err;
  }

  if (zip_entry_open(this->mpHandle, arEntryKey.c_str()) < 0) {
    return ZipArchiveError::ENTRY_WRITE_FAILED;
  }

  if (zip_entry_write(this->mpHandle, apBuffer, aSize) < 0) {
    zip_entry_close(this->mpHandle);
    return ZipArchiveError::ENTRY_WRITE_FAILED;
  }

  if (zip_entry_close(this->mpHandle) < 0) {
    return ZipArchiveError::ENTRY_WRITE_FAILED;
  }

  return ZipArchiveError::NONE;
}

ZipArchiveError
ZipArchiveTransaction::deleteEntry(const std::string &arEntryKey) {
  // ensure we are connected in write mode
  ZipArchiveError err = this->connect(ZipArchiveMode::WRITE);
  if (err != ZipArchiveError::NONE) {
    return err;
  }

  std::string entryKey = arEntryKey;
  char *const entries[] = {entryKey.data()};
  if (zip_entries_delete(this->mpHandle, entries, 1) < 0) {
    return ZipArchiveError::UNKNOWN;
  }

  return ZipArchiveError::NONE;
}

} // namespace vnvg::storage