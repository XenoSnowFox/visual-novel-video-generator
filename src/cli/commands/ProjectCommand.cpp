#include <memory>

#include "cli/commands/ProjectCommand.hpp"
#include "cli/commands/project/CreateProjectCommand.hpp"
#include "cli/commands/project/UpdateProjectCommand.hpp"

namespace vnvg::cli::commands {

ProjectCommand::ProjectCommand(RootCommand *apParentCommand)
    : CommandProcessor("project", "Manage visual novel project files.",
                       apParentCommand) {

  this->addSubcommand(std::make_shared<project::CreateProjectCommand>(this));
  this->addSubcommand(std::make_shared<project::UpdateProjectCommand>(this));
}
} // namespace vnvg::cli::commands
