#include <filesystem>
#include <memory>
#include <optional>
#include <string>
#include <utility>

#include "cli/commands/project/UpdateProjectCommand.hpp"
#include "project/ProjectArchive.hpp"
#include "project/ProjectManifest.hpp"

namespace vnvg::cli::commands::project {

UpdateProjectCommand::UpdateProjectCommand(ProjectCommand *apParentCommand)
    : CommandProcessor("update", "Update an existing project file.",
                       apParentCommand) {

  this->addArgument(
      std::make_shared<CommandOptionArgument>(CommandOptionArgument{
          {"New name stored in the project.", "PROJECT_NAME",
           [this](std::optional<std::string> aArg) {
             this->mProjectName = std::move(aArg);
           }},
          {"--name"}}));

  this->addPositionalArgument(std::make_shared<CommandArgument>(CommandArgument{
      .summary = "Path to the project file.",
      .argumentName = "FILENAME",
      .callback =
          [this](std::optional<std::string> aArg) {
            this->mFilename = std::move(aArg);
          },
  }));
}

int UpdateProjectCommand::executeCommand() const {
  if (!this->mProjectName) {
    return 0;
  }

  const std::filesystem::path projectPath(this->mFilename.value());
  vnvg::project::ProjectArchive projectArchive(projectPath);

  const vnvg::project::ProjectArchiveError error =
      projectArchive.editProjectManifest(
          [this](vnvg::project::ProjectManifest &arManifest) {
            if (this->mProjectName) {
              arManifest.setProjectName(this->mProjectName.value());
            }
          });

  if (error != vnvg::project::ProjectArchiveError::NONE) {
    return 1;
  }

  return 0;
}

} // namespace vnvg::cli::commands::project
