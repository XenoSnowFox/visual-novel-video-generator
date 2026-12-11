#include "project/ProjectArchiveTransaction.hpp"

namespace vnvg::project {

ProjectArchiveTransaction::ProjectArchiveTransaction(
    storage::ZipArchiveTransaction &arTransaction)
    : mTransaction(arTransaction) {}

ProjectArchiveError
ProjectArchiveTransaction::set(const ProjectArchiveKey &arKey,
                               std::string arValue) {
  std::string key = getProjectArchiveKeyString(arKey);
  if (key == "") {
    return ProjectArchiveError::ENTRY_WRITE_FAILED;
  }

  storage::ZipArchiveError zipError =
      this->mTransaction.writeEntry(key, arValue);

  if (zipError != storage::ZipArchiveError::NONE) {
    return ProjectArchiveError::ENTRY_WRITE_FAILED;
  }

  return ProjectArchiveError::NONE;
}
} // namespace vnvg::project
