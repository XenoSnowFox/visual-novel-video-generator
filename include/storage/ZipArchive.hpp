#pragma once

#include <filesystem>
#include <functional>
#include <string>

#include "storage/ZipArchiveError.hpp"
#include "storage/ZipArchiveState.hpp"
#include "storage/ZipArchiveTransaction.hpp"

namespace vnvg::storage {

/**
 * @brief Provides convenience operations for a ZIP archive at a fixed path.
 *
 * Construction records the path but does not open or validate the archive.
 * Entry operations each use a temporary `ZipArchiveTransaction`, so the
 * facade itself retains no open ZIP handle between calls.
 *
 * Operations are not locked or atomic. Callers are responsible for avoiding
 * concurrent access to the same archive.
 */
class ZipArchive {
public:
  /**
   * @brief Stores a ZIP archive path without opening or validating it.
   *
   * @param aPath Filesystem path to use for all subsequent operations. The
   * path is copied into this object.
   */
  ZipArchive(const std::filesystem::path aPath);

  /**
   * @brief Releases archive resources.
   *
   * The current implementation owns no persistent open handle.
   */
  ~ZipArchive();

  /**
   * @brief Determines whether the archive path currently exists.
   *
   * This reports filesystem presence only; it does not verify that the entry
   * is a file or a readable ZIP archive.
   *
   * @return `true` when any filesystem entry exists at the stored path;
   * otherwise `false`.
   */
  bool exists() const;

  /**
   * @brief Creates an empty archive without overwriting an existing path.
   *
   * @return `NONE` after successful creation, `ARCHIVE_ALREADY_EXISTS` when
   * the path is occupied, or `UNKNOWN` if the ZIP backend cannot create the
   * archive.
   */
  ZipArchiveError create() { return this->create(false); }

  /**
   * @brief Creates an empty archive, optionally replacing an existing file.
   *
   * @param aOverwriteExisting When `true`, permits writing over an existing
   * path; when `false`, an occupied path returns `ARCHIVE_ALREADY_EXISTS`.
   * @return `NONE` after successful creation, `ARCHIVE_ALREADY_EXISTS` when
   * overwrite is disabled and the path is occupied, or `UNKNOWN` when the ZIP
   * backend cannot open the archive for writing.
   */
  ZipArchiveError create(bool aOverwriteExisting);

  /**
   * @brief Writes a binary entry to the archive.
   *
   * The current implementation opens the backend in write mode for every call.
   * Consequently, callers must not assume that entries already in the archive
   * are preserved. The buffer must remain valid for the duration of the call.
   *
   * @param arEntryKey Archive-relative key for the entry.
   * @param apBuffer Buffer containing the bytes to write. Its type and lifetime
   * are controlled by the caller.
   * @param aSize Number of bytes to write from the buffer.
   * @return `NONE` after writing the entry, `ENTRY_WRITE_FAILED` when the
   * entry cannot be opened or written, or `UNKNOWN` when the archive cannot be
   * opened.
   */
  ZipArchiveError writeEntry(const std::string &arEntryKey,
                             const void *apBuffer, std::size_t aSize);

  /**
   * @brief Writes a string's complete byte sequence as an entry.
   *
   * This overload forwards the string storage to the binary overload and does
   * not retain the string. It has the same write-mode replacement limitation
   * as the binary overload.
   *
   * @param arEntryKey Archive-relative key for the entry.
   * @param arEntryValue Bytes to store in the entry.
   * @return `NONE` after writing the entry, or the error returned by the
   * binary overload.
   */
  ZipArchiveError writeEntry(const std::string &arEntryKey,
                             const std::string &arEntryValue) {
    return this->writeEntry(arEntryKey, arEntryValue.data(),
                            arEntryValue.size());
  }

  /**
   * @brief Reads an archive entry into a string stream.
   *
   * On success, the destination's contents are replaced, its stream state is
   * cleared, and its read position is reset to the beginning. The destination
   * is not guaranteed to be preserved when reading fails.
   *
   * @param arEntryKey Archive-relative key of the entry to read.
   * @param out_stream Stream that receives the entry bytes.
   * @return `NONE` after reading the entry, `ENTRY_READ_FAILED` when the entry
   * cannot be opened or read, or `UNKNOWN` when the archive cannot be opened.
   */
  ZipArchiveError readEntry(const std::string &arEntryKey,
                            std::stringstream &out_stream);

  /**
   * @brief Requests deletion of an entry from the archive.
   *
   * The current implementation opens the backend in write mode for this
   * operation, rather than append mode. Callers must therefore not rely on
   * other archive entries being preserved.
   *
   * @param arEntryKey Archive-relative key of the entry to remove.
   * @return `NONE` when deletion completes, including when no matching entry
   * was deleted, or `UNKNOWN` when the archive cannot be opened or entries
   * cannot be deleted.
   */
  ZipArchiveError deleteEntry(const std::string &arEntryKey);

  /**
   * @brief Runs a callback with temporary access to this archive.
   *
   * A transaction object is created for the stored path and passed to the
   * callback by reference. Its backend handle remains available for the
   * duration of the callback and is closed when this method returns. This does
   * not provide rollback or automatic error recovery; operations completed
   * before the callback returns remain applied.
   *
   * @param aCallback Callback that receives the temporary transaction and
   * returns the result of its archive operations. The reference must not be
   * retained or used after the callback returns.
   * @return The error returned by `aCallback`.
   */
  ZipArchiveError transaction(
      std::function<ZipArchiveError(ZipArchiveTransaction &)> aCallback);

private:
  /**
   * @brief Filesystem path associated with this archive.
   *
   * The path is copied during construction and remains unchanged.
   */
  const std::filesystem::path mPath;

  /**
   * @brief Retained logical state for compatibility with archive operations.
   *
   * The facade currently remains in `CLOSED` because backend state is held by
   * temporary transaction objects instead of this object.
   */
  ZipArchiveState mState = ZipArchiveState::CLOSED;
};

} // namespace vnvg::storage