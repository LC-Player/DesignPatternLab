#pragma once
#include "Components/Workspace.h"
#include "Core.h"
#include "CommandDispatcher.h"

class Application {
public:
	Application() = default;
	~Application();
	void Init();
	void Run() const;

private:
	Scope<Workspace> m_Workspace;
};
