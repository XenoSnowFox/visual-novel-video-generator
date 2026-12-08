#pragma once

namespace vnvg::storage {
/**
 * @brief Reports the result of a ZIP archive operation.
 */
enum ZipArchiveError {
  /**
   * @brief The operation completed successfully.
   */
  NONE = 0,

  /**
   * @brief An unknown or unexpected operation error occurred.
   */
  UNKNOWN,

  /**
   * @brief The process failed to gain an exclusive lock on the archive file.
   */
  LOCK_ACQUISITION_FAILED,

  /**
   * @brief Creation was requested without overwriting an existing archive.
   */
  ARCHIVE_ALREADY_EXISTS,

  /**
   * @brief The process failed to write an entry into the archive.
   */
  ENTRY_WRITE_FAILED,

  /**
   * @brief The process failed to read an entry from the archive.
   */
  ENTRY_READ_FAILED,
};
} // namespace vnvg::storage