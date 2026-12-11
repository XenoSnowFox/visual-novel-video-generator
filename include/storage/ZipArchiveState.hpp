#pragma once

namespace vnvg::storage {
/**
 * @brief Tracks the access state of a ZIP archive.
 */
enum ZipArchiveState {
  /**
   * @brief No archive access is currently active.
   */
  CLOSED = 0,

  /**
   * @brief The archive is available for read-only access.
   */
  READ_ONLY = 1,

  /**
   * @brief The archive is available for read and write access.
   */
  READ_WRITE = 2
};

} // namespace vnvg::storage
