#pragma once

#include <memory>

#include "project/ProjectArchiveError.hpp"
#include "project/ProjectArchiveKey.hpp"
#include "storage/ZipArchiveTransaction.hpp"

namespace vnvg::project {
class ProjectArchiveTransaction {
public:
  explicit ProjectArchiveTransaction(
      storage::ZipArchiveTransaction &arTransaction);
  /**
   * @brief Destroys the project-level wrapper without owning the source
   * storage transaction.
   */
  ~ProjectArchiveTransaction() = default;

  ProjectArchiveError set(const ProjectArchiveKey &arKey, std::string aValue);

private:
  storage::ZipArchiveTransaction mTransaction;
};
} // namespace vnvg::project
