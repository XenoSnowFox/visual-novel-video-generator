#include <filesystem>
#include <iostream>
#include <memory>
#include <optional>
#include <string>

#include "cli/commands/project/CreateProjectCommand.hpp"
#include "project/ProjectArchive.hpp"
#include "project/ProjectName.hpp"

namespace vnvg::cli::commands::project {

CreateProjectCommand::CreateProjectCommand(ProjectCommand *apParentCommand)
    : CommandProcessor("create", "Create a new project file.",
                       apParentCommand) {

  this->addPositionalArgument(std::make_shared<CommandArgument>(CommandArgument{
      .summary = "Name stored in the new project.",
      .argumentName = "PROJECT_NAME",
      .callback =
          [this](std::optional<std::string> aArg) {
            this->mProjectName = aArg.value();
          },
  }));

  this->addPositionalArgument(std::make_shared<CommandArgument>(CommandArgument{
      .summary = "Path for the new project file.",
      .argumentName = "FILENAME",
      .callback =
          [this](std::optional<std::string> aArg) {
            this->mFilename = aArg.value();
          },
  }));
}

int CreateProjectCommand::executeCommand() const {

  //
  const vnvg::project::ProjectName projectName(
      this->mProjectName.value_or("Untitled Project"));

  // create the project archive class
  const std::filesystem::path projectPath(this->mFilename.value());
  vnvg::project::ProjectArchive projectArchive(projectPath);

  // create the file
  const vnvg::project::ProjectArchiveError createError =
      projectArchive.create(false);
  if (createError ==
      vnvg::project::ProjectArchiveError::ARCHIVE_ALREADY_EXISTS) {
    std::cerr << "Error: file '" << projectPath.string()
              << "' already exists.\n";
    return 1;
  }
  if (createError != vnvg::project::ProjectArchiveError::NONE) {
    std::cerr << "Error: could not create project file '"
              << projectPath.string() << "'.\n";
    return 1;
  }

  const vnvg::project::ProjectArchiveError transactionError =
      projectArchive.transaction(
          [&projectName](
              vnvg::project::ProjectArchiveTransaction &transaction) {
            return transaction.set(
                vnvg::project::ProjectArchiveKey::PROJECT_NAME,
                projectName.str());
          });
  if (transactionError != vnvg::project::ProjectArchiveError::NONE) {
    std::cerr << "Error: could not write the project manifest to '"
              << projectPath.string() << "'.\n";
    return 1;
  }

  std::cout << "Project '" << this->mProjectName.value() << "' was created at '"
            << projectPath.string() << "'.\n";

  return 0;
}
} // namespace vnvg::cli::commands::project
