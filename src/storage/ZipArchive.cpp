#include "storage/ZipArchive.hpp"
#include "storage/FileLock.hpp"

#include <stdexcept>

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

ZipArchive::ZipArchive(const std::filesystem::path aPath) : mPath(aPath) {}

ZipArchive::~ZipArchive() {}

bool ZipArchive::exists() const { return std::filesystem::exists(mPath); }

ZipArchiveError ZipArchive::create(bool aOverwriteExisting) {
  FileLock lock(this->mPath);
  if (!lock.IsLocked()) {
    return ZipArchiveError::LOCK_ACQUISITION_FAILED;
  }

  if (!aOverwriteExisting && this->exists()) {
    return ZipArchiveError::ARCHIVE_ALREADY_EXISTS;
  }

  struct ::zip_t *zip =
      zip_open(this->mPath.string().c_str(), ZIP_DEFAULT_COMPRESSION_LEVEL,
               ZipArchiveMode::WRITE);
  if (!zip) {
    return ZipArchiveError::UNKNOWN;
  }
  zip_close(zip);

  return ZipArchiveError::NONE;
}

ZipArchiveError ZipArchive::writeEntry(const std::string &arEntryKey,
                                       const void *apBuffer,
                                       std::size_t aSize) {
  FileLock lock(this->mPath);
  if (!lock.IsLocked()) {
    return ZipArchiveError::LOCK_ACQUISITION_FAILED;
  }

  struct ::zip_t *zip =
      zip_open(this->mPath.string().c_str(), ZIP_DEFAULT_COMPRESSION_LEVEL,
               ZipArchiveMode::APPEND);
  if (!zip) {
    return ZipArchiveError::UNKNOWN;
  }

  if (zip_entry_open(zip, arEntryKey.c_str()) < 0) {
    zip_close(zip);
    return ZipArchiveError::ENTRY_WRITE_FAILED;
  }

  if (zip_entry_write(zip, apBuffer, aSize) < 0) {
    zip_entry_close(zip);
    zip_close(zip);
    return ZipArchiveError::ENTRY_WRITE_FAILED;
  }

  if (zip_entry_close(zip) < 0) {
    zip_close(zip);
    return ZipArchiveError::ENTRY_WRITE_FAILED;
  }
  zip_close(zip);
  return ZipArchiveError::NONE;
}

ZipArchiveError ZipArchive::readEntry(const std::string &arEntryKey,
                                      std::stringstream &out_stream) {
  FileLock lock(this->mPath);
  if (!lock.IsLocked()) {
    return ZipArchiveError::LOCK_ACQUISITION_FAILED;
  }

  struct ::zip_t *zip =
      zip_open(this->mPath.string().c_str(), ZIP_DEFAULT_COMPRESSION_LEVEL,
               ZipArchiveMode::READ);
  if (!zip) {
    return ZipArchiveError::UNKNOWN;
  }

  if (zip_entry_open(zip, arEntryKey.c_str()) < 0) {
    zip_close(zip);
    return ZipArchiveError::ENTRY_READ_FAILED;
  }

  void *buf = nullptr;
  size_t bufsize = 0;
  ssize_t read_bytes = zip_entry_read(zip, &buf, &bufsize);
  if (read_bytes < 0 || !buf) {
    zip_entry_close(zip);
    zip_close(zip);
    return ZipArchiveError::ENTRY_READ_FAILED;
  }

  out_stream.str(std::string(static_cast<const char *>(buf),
                             static_cast<size_t>(read_bytes)));
  out_stream.clear();                 // Reset eofbit / failbit flags
  out_stream.seekg(0, std::ios::beg); // Reset read pointer to the beginning

  // Free heap memory allocated by zip_entry_read
  free(buf);

  zip_entry_close(zip);
  zip_close(zip);

  return ZipArchiveError::NONE;
}

ZipArchiveError ZipArchive::deleteEntry(const std::string &arEntryKey) {
  FileLock lock(this->mPath);
  if (!lock.IsLocked()) {
    return ZipArchiveError::LOCK_ACQUISITION_FAILED;
  }

  struct ::zip_t *zip = zip_open(this->mPath.string().c_str(),
                                 ZIP_DEFAULT_COMPRESSION_LEVEL, 'd');
  if (!zip) {
    return ZipArchiveError::UNKNOWN;
  }

  std::string entryKey = arEntryKey;
  char *const entries[] = {entryKey.data()};
  if (zip_entries_delete(zip, entries, 1) < 0) {
    zip_close(zip);
    return ZipArchiveError::UNKNOWN;
  }

  zip_close(zip);
  return ZipArchiveError::NONE;
}

ZipArchive2::ZipArchive2(const std::filesystem::path aPath,
                         const ZipArchiveMode aMode) {

  int errnum = 0;

  this->mpHandle = zip_openwitherror(
      aPath.string().c_str(), ZIP_DEFAULT_COMPRESSION_LEVEL, aMode, &errnum);

  if (!this->mpHandle) {
    const char *err = zip_strerror(errnum);
    throw std::runtime_error(std::string("Zip Archive Error: ") + err + ".");
  }
}

ZipArchive2::~ZipArchive2() { zip_close(this->mpHandle); }

ZipArchiveError IReadableZipArchive::readEntry(const std::string &arEntryKey,
                                               std::stringstream &out_stream) {
  // fetch the zip file handle - it should be open in a mode we can work with
  struct ::zip_t *zip = this->getFileHandle();
  if (!zip) {
    return ZipArchiveError::UNKNOWN;
  }

  if (zip_entry_open(zip, arEntryKey.c_str()) < 0) {
    zip_close(zip);
    return ZipArchiveError::ENTRY_READ_FAILED;
  }

  void *buf = nullptr;
  size_t bufsize = 0;
  ssize_t read_bytes = zip_entry_read(zip, &buf, &bufsize);
  if (read_bytes < 0 || !buf) {
    zip_entry_close(zip);
    return ZipArchiveError::ENTRY_READ_FAILED;
  }

  out_stream.str(std::string(static_cast<const char *>(buf),
                             static_cast<size_t>(read_bytes)));
  out_stream.clear();                 // Reset eofbit / failbit flags
  out_stream.seekg(0, std::ios::beg); // Reset read pointer to the beginning

  // Free heap memory allocated by zip_entry_read
  free(buf);

  zip_entry_close(zip);

  return ZipArchiveError::NONE;
}

ZipArchiveError IWriteableZipArchive::writeEntry(const std::string &arEntryKey,
                                                 const void *apBuffer,
                                                 std::size_t aSize) {

  struct ::zip_t *zip = this->getFileHandle();
  if (!zip) {
    return ZipArchiveError::UNKNOWN;
  }

  if (zip_entry_open(zip, arEntryKey.c_str()) < 0) {

    return ZipArchiveError::ENTRY_WRITE_FAILED;
  }

  if (zip_entry_write(zip, apBuffer, aSize) < 0) {
    zip_entry_close(zip);

    return ZipArchiveError::ENTRY_WRITE_FAILED;
  }

  if (zip_entry_close(zip) < 0) {

    return ZipArchiveError::ENTRY_WRITE_FAILED;
  }

  return ZipArchiveError::NONE;
}

ZipArchiveError
IWriteableZipArchive::deleteEntry(const std::string &arEntryKey) {

  struct ::zip_t *zip = this->getFileHandle();
  if (!zip) {
    return ZipArchiveError::UNKNOWN;
  }

  std::string entryKey = arEntryKey;
  char *const entries[] = {entryKey.data()};
  if (zip_entries_delete(zip, entries, 1) < 0) {

    return ZipArchiveError::UNKNOWN;
  }

  return ZipArchiveError::NONE;
}

} // namespace vnvg::storage
