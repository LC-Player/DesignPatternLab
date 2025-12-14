// Application.cpp

#include <fstream>
#include <sstream>
#include <string>
#include <iostream>
#include "Application.h"
#include "Core.h"
#include "Components/Workspace.h"
#include "Command.h"
#include "Outputer.h"
#include "nlohmann/json.hpp"

Application::~Application()
{
	Outputer::InfoLn() << "Shutting down...";
}

void Application::Init() {
	Outputer::InfoLn() << "Initializing...";
	std::ifstream in("data/.editor_workspace");
	std::stringstream buffer;
	if (in) {
		buffer << in.rdbuf();
	}
	m_Workspace = CreateScope<Workspace>();
	auto stat = CreateRef<Statistics>();
	m_Workspace->Init(buffer.str(), stat);
	stat->Initiate();
}

void Application::Run() const {
	Outputer::InfoLn() << "Ready.";
	while (m_Workspace->GetRunning()) {
		std::string cmdText;
		std::getline(std::cin, cmdText);
		// empty string
		if (cmdText.find_first_not_of(" \n\t") == std::string::npos)
			continue;
		Command command(cmdText);
		// validate the command with error info
		if (!command.Validate())
			continue;
		m_Workspace->Dispatch(command);
	}
}
