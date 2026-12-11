
#include "project/ProjectArchive.hpp"
#include "storage/ZipArchiveTransaction.hpp"

namespace vnvg::project {

ProjectArchive::ProjectArchive(const std::filesystem::path &arFilename)
    : mZipArchive(arFilename) {}

bool ProjectArchive::exists() const { return this->mZipArchive.exists(); }

ProjectArchiveError ProjectArchive::create(bool aOverwriteExisting) {

  const storage::ZipArchiveError zipError =
      this->mZipArchive.create(aOverwriteExisting);

  if (zipError == storage::ZipArchiveError::ARCHIVE_ALREADY_EXISTS) {
    return ProjectArchiveError::ARCHIVE_ALREADY_EXISTS;
  }

  if (zipError != storage::ZipArchiveError::NONE) {
    return ProjectArchiveError::UNKNOWN;
  }

  return this->transaction([](ProjectArchiveTransaction &arTransaction) {
    return arTransaction.set(ProjectArchiveKey::PROJECT_NAME,
                             "Untitled Project");
  });
}

ProjectArchiveError ProjectArchive::transaction(
    std::function<ProjectArchiveError(ProjectArchiveTransaction &)> aCallback) {

  if (!this->exists()) {
    return ProjectArchiveError::FILE_DOES_NOT_EXIST;
  }

  ProjectArchiveError projectError = ProjectArchiveError::NONE;

  const storage::ZipArchiveError zipError = this->mZipArchive.transaction(
      [&aCallback,
       &projectError](storage::ZipArchiveTransaction &arTransaction) {
        ProjectArchiveTransaction projectTransaction(arTransaction);
        projectError = aCallback(projectTransaction);
        return storage::ZipArchiveError::NONE;
      });

  return zipError == storage::ZipArchiveError::NONE
             ? projectError
             : ProjectArchiveError::UNKNOWN;
}
} // namespace vnvg::project
