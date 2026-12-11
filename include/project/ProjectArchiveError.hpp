#pragma once

namespace vnvg::project {
/**
 * @brief Reports the result of a ZIP archive operation.
 */
enum ProjectArchiveError {
  /**
   * @brief The operation completed successfully.
   */
  NONE = 0,

  /**
   * @brief An unknown or unexpected operation error occurred.
   */
  UNKNOWN,

  ARCHIVE_ALREADY_EXISTS,

  /**
   * @brief The project archive file doesn't exist.
   */
  FILE_DOES_NOT_EXIST,

  /**
   * @brief The process failed to write an entry into the archive.
   */
  ENTRY_WRITE_FAILED,

  /**
   * @brief The process failed to read an entry from the archive.
   */
  ENTRY_READ_FAILED,
};
} // namespace vnvg::project
