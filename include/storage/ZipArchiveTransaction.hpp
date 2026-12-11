#pragma once

#include "zip.h"
#include <cstddef>
#include <filesystem>
#include <memory>
#include <string>

#include "storage/ZipArchiveError.hpp"
#include "storage/ZipArchiveMode.hpp"
#include "storage/ZipArchiveState.hpp"

namespace vnvg::storage {

/**
 * @brief Maintains a ZIP backend handle for one archive operation scope.
 *
 * Construction records the archive path without opening it. A public operation
 * connects to the backend in the required mode, and destruction closes the
 * handle. This class is not an atomic transaction: it provides no rollback,
 * concurrent-access coordination, or sidecar locking.
 */
class ZipArchiveTransaction {
public:
  /**
   * @brief Stores a ZIP archive path without opening it.
   *
   * @param aPath Filesystem path to use for backend connections. The path is
   * copied into this object.
   */
  ZipArchiveTransaction(const std::filesystem::path aPath);

  /**
   * @brief Closes the retained backend handle, if one is open.
   */
  ~ZipArchiveTransaction();

  /**
   * @brief Reads an archive entry into a string stream.
   *
   * This method connects in read mode. On success, the destination's contents
   * are replaced, its stream state is cleared, and its read position is reset
   * to the beginning. The destination is not guaranteed to be preserved when
   * reading fails.
   *
   * @param arEntryKey Archive-relative key of the entry to read.
   * @param out_stream Stream that receives the entry bytes.
   * @return `NONE` after reading the entry, `ENTRY_READ_FAILED` when the entry
   * cannot be opened or read, or `UNKNOWN` when the archive cannot be opened.
   */
  ZipArchiveError readEntry(const std::string &arEntryKey,
                            std::stringstream &out_stream);

  /**
   * @brief Writes a binary entry to the archive.
   *
   * The current implementation connects in write mode, which creates a fresh
   * archive rather than preserving existing entries. The buffer must remain
   * valid for the duration of the call. A previously open handle is closed
   * before the new connection is established.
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
   * @brief Requests deletion of an entry from the archive.
   *
   * The current implementation connects in write mode rather than append mode,
   * so callers must not rely on other archive entries being preserved.
   *
   * @param arEntryKey Archive-relative key of the entry to remove.
   * @return `NONE` when deletion completes, including when no matching entry
   * was deleted, or `UNKNOWN` when the archive cannot be opened or entries
   * cannot be deleted.
   */
  ZipArchiveError deleteEntry(const std::string &arEntryKey);

private:
  /**
   * @brief Opens or changes the retained backend connection to a requested
   * mode.
   *
   * Read mode opens a connection only when the current state is closed;
   * otherwise, the existing connection is left unchanged. Append mode reuses
   * an existing read-write connection; otherwise it closes the current
   * connection before opening. Write mode always closes and reopens the
   * archive. Consequently, callers should not request read mode from a
   * transaction whose existing connection is read-write.
   *
   * @param aMode Backend access mode requested for the next operation.
   * @return `NONE` when the requested connection is usable, or `UNKNOWN` when
   * the ZIP backend cannot open the archive.
   */
  ZipArchiveError connect(const ZipArchiveMode aMode);

  /**
   * @brief Closes the retained backend handle and resets the logical state.
   *
   * This method has no handle-level effect when the transaction is already
   * closed.
   *
   * @return `NONE`.
   */
  ZipArchiveError close();

private:
  /**
   * @brief Filesystem path associated with this archive.
   *
   * The path is copied during construction and remains unchanged.
   */
  const std::filesystem::path mPath;

  /**
   * @brief Current access state of the retained backend connection.
   *
   * The state is updated when a connection is opened or closed.
   */
  ZipArchiveState mState = ZipArchiveState::CLOSED;

  /**
   * @brief Backend ZIP handle owned by this transaction.
   *
   * The pointer is `nullptr` while closed and is released by `close()`.
   * Callers never receive it directly.
   */
  struct ::zip_t *mpHandle = nullptr;
};
} // namespace vnvg::storage