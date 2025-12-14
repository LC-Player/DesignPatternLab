// Workspace.h

#pragma once
#include <string>
#include <vector>

#include "nlohmann/json.hpp"

#include "Core.h"
#include "Command.h"
#include "Logging.h"
#include "TextEditor.h"
#include "CommandDispatcher.h"
#include "Statistics.h"


class Workspace : public CommandExecutor{
public:
	explicit Workspace();
	void Init(const std::string& workspaceData, Ref<Statistics> stats );
	~Workspace() override = default;

	Ref<Editor> GetCurrentEditor() {
		if (m_CurrentEditor < 0 || m_CurrentEditor >= m_Editors.size())
			return nullptr;
		return m_Editors[m_CurrentEditor];
	}
	int GetCurrentEditorIndex() const { return m_CurrentEditor; }
	LogMode GetLogMode() const { return m_LogMode; }

	void Dispatch(const Command& command);
	void Handle(const Command& command) override;


	bool GetRunning() const { return m_Running; }
protected:
	void RegisterCommandHandlingStrategies() override;
private:
	bool HandleLoad       (const Command& command);
	bool HandleSave       (const Command& command);
	bool HandleInit       (const Command& command);
	bool HandleClose      (const Command& command);
	bool HandleEdit       (const Command& command);
	bool HandleEditorList (const Command& command);
	bool HandleDirTree    (const Command& command);
	bool HandleLogOn      (const Command& command);
	bool HandleLogOff     (const Command& command);
	bool HandleLogShow    (const Command& command);
	bool HandleExit       (const Command& command);
	bool HandleSpellCheck (const Command& command);

	inline void SwitchToEditor(const int index)  {
		m_CurrentEditor = index;
		m_Statistics->SwitchTo(index);
	}

	void CreateEditorByFilePath(const std::string& fp);
	int GetLastEditorIndex() const;

	void ExportState() const ;
	nlohmann::json SerializeJson() const;
	void DeserializeJson(const nlohmann::json& j);
	Ref<Editor> GetEditorByPath(const std::string& path) const;
	int GetEditorIndexByPath(const std::string& path) const;
	void UpdateLogMode(LogMode logMode);

private:
	CommandDispatcher<Workspace> m_Dispatcher;
	Ref<Statistics> m_Statistics;
	int m_CurrentEditor{};
	std::vector<Ref<Editor>> m_Editors;
	bool m_Running = true;
	LogMode m_LogMode;
	Scope<Logger> m_Logger;
};

