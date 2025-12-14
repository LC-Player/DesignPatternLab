#include "test.h"
#include <iostream>
#include <cassert>
#include <filesystem>
#include <fstream>
#include <sstream>
#include <string>
#include <memory>

#include "XMLEditor.h"
#include "Components/TextEditor.h"
#include "Components/Workspace.h"
int mainTest() {
    std::cout << "  ######## Starting tests ########" << std::endl << std::endl;

    TestCommand();
    TestLogger();
    TestTextEditor();
    TestXMLEditor();
    TestWorkspace();

    std::cout << " ######## All tests passed! ########" << std::endl << std::endl;
    return 0;
}

void TestCommand() {
    std::cout << "======== Testing Command ========" << std::endl;

    Command emptyCommand("  ");
    assert(!emptyCommand.Validate());
    std::cout << "Passed: empty command" << std::endl;

    Command illegalCommand("Wow! Command");
    assert(!illegalCommand.Validate());
    std::cout << "Passed: illegal command" << std::endl;

    Command wrongArgCommand("init");
    assert(!wrongArgCommand.Validate());
    std::cout << "Passed: command with wrong argument" << std::endl;

    Command replaceCommand("replace 3:5 2 \"hello  world!\"");
    assert(replaceCommand.Validate());
    std::cout << "Passed: replace command with 3 arguments and quotes" << std::endl;

    Command logCommand("log-show");
    assert(logCommand.GetType() == Command::Type::LogShow);
    std::cout << "Passed: log-show command with type check" << std::endl;

    std::cout << "======== End of Command Tests =========" << std::endl << std::endl;
}

void TestLogger() {
    std::cout << "======== Testing Logger ========" << std::endl;
    Logger* testLogger = new Logger(".test.log");
    Command command("show");
    testLogger->Log(command);
    assert(testLogger->GetBuffer().find("session start at ") != std::string::npos);
    assert(testLogger->GetBuffer().find("show") != std::string::npos);
    testLogger->Save();
    delete testLogger;
    std::cout << "Passed: logger" << std::endl;

    Logger* existingFileLogger = new Logger(".test.log");
    Command initCommand("init a");
    existingFileLogger->Log(initCommand);
    existingFileLogger->Save();
    delete existingFileLogger;
    std::ifstream logFile(".test.log");
    std::stringstream buffer;
    buffer << logFile.rdbuf();
    assert(buffer.str().find("show") != std::string::npos);
    assert(buffer.str().find("init") != std::string::npos);
    logFile.close();
    std::cout << "Passed: logger with exising file" << std::endl;

    std::filesystem::remove((".test.log"));

    std::cout << "======== End of Logger Testing ========" << std::endl << std::endl;
}

void TestTextEditor() {
    std::cout << "======== Testing Text Editor ========" << std::endl;
    Ref<TextEditor> emptyFileEditor = CreateRef<TextEditor>("testfile/emptyfile");
    assert(emptyFileEditor->GetLines().empty());
    assert(emptyFileEditor->GetLogMode() != LogMode::WithLog);
    assert(emptyFileEditor->IsModified() == false);
    std::cout << "Passed: open existing empty file in Editor" << std::endl;

    Ref<TextEditor> logFileEditor = CreateRef<TextEditor>("testfile/logstatedfile");
    assert(logFileEditor->GetLines().size() == 2);
    assert(logFileEditor->GetLogMode() == LogMode::WithLog);
    std::cout << "Passed: open existing `# log` file in Editor" << std::endl;

    Ref<TextEditor> tempFileEditor = CreateRef<TextEditor>("testfile/tempeditorfile");
    std::cout << "Passed: open new file" << std::endl;

    Command appendCommand("append \"append test!\"");
    tempFileEditor->Handle(appendCommand);
    assert(tempFileEditor->GetLines()[0] == "append test!");
    std::cout << "Passed: append" << std::endl;
    Command replaceCommand("replace 1:8 4 replace");
    tempFileEditor->Handle(replaceCommand);
    assert(tempFileEditor->GetLines()[0] == "append replace!");
    std::cout << "Passed: replace" << std::endl;

    tempFileEditor->SetLogMode(LogMode::WithLog);

    Command insertCommand("insert 1:1 insert\\ninsert\\n");
    tempFileEditor->Handle(insertCommand);
    assert(tempFileEditor->GetLines()[0] == "insert");
    assert(tempFileEditor->GetLines()[1] == "insert");
    std::cout << "Passed: insert" << std::endl;

    Command undoCommand("undo");
    tempFileEditor->Handle(undoCommand);
    assert(tempFileEditor->GetLines()[0] == "append replace!");
    std::cout << "Passed: undo" << std::endl;

    Command redoCommand("redo");
    tempFileEditor->Handle(redoCommand);
    assert(tempFileEditor->GetLines()[0] == "insert");
    assert(tempFileEditor->GetLines()[1] == "insert");
    std::cout << "Passed: redo" << std::endl;

    assert(tempFileEditor->GetLogger()->GetBuffer().find("insert") != std::string::npos);
    assert(tempFileEditor->GetLogger()->GetBuffer().find("append") == std::string::npos);
    std::cout << "Passed: editor log mode and logging" << std::endl;

    tempFileEditor->Save();
    assert(!tempFileEditor->IsModified());
    std::cout << "Passed: saving" << std::endl;

    std::filesystem::remove("testfile/tempeditorfile");

    std::cout << "======== End of Text Editor Testing ========" << std::endl << std::endl;
}

void TestXMLEditor() {
    std::cout << "======== Testing XML Editor ========" << std::endl;


    Ref<XMLEditor> emptyFileEditor = CreateRef<XMLEditor>("testfile/emptyfile");
    std::cout << "Passed: open empty xml file" << std::endl;
    {
        Command appendChild("append-child AppendChildNodeLabel AppendChildNodeId root \"child1\" ");
        emptyFileEditor->Handle(appendChild);
        assert(emptyFileEditor->GetDocument().root->GetChildren()[0]->GetId() == "AppendChildNodeId");
        std::cout << "Passed: append-child" << std::endl;
    }
    {
        Command insertBefore("insert-before InsertChildNodeLabel InsertChildNodeId AppendChildNodeId \"child1\" ");
        emptyFileEditor->Handle(insertBefore);
        assert(emptyFileEditor->GetDocument().root->GetChildren()[0]->GetId() == "InsertChildNodeId");
        assert(emptyFileEditor->GetDocument().root->GetChildren()[1]->GetId() == "AppendChildNodeId");
        std::cout << "Passed: insert-before" << std::endl;
    }
    {
        Command insertBeforeRoot("insert-before InsertChildNodeLabel InsertChildNodeId AppendChildNodeId \"child1\" ");
        emptyFileEditor->Handle(insertBeforeRoot);
        assert(emptyFileEditor->GetDocument().root->GetChildren()[0]->GetId() == "InsertChildNodeId");
        assert(emptyFileEditor->GetDocument().root->GetChildren()[1]->GetId() == "AppendChildNodeId");
        std::cout << "Passed: attempt to insert before root" << std::endl;
    }
    {
        Command insertBeforeUnknownId("insert-before InsertChildNodeLabel InsertChildNodeId UnknownId \"child1\" ");
        emptyFileEditor->Handle(insertBeforeUnknownId);
        assert(emptyFileEditor->GetDocument().root->GetChildren()[0]->GetId() == "InsertChildNodeId");
        assert(emptyFileEditor->GetDocument().root->GetChildren()[1]->GetId() == "AppendChildNodeId");
        std::cout << "Passed: attempt to insert before unknown id" << std::endl;
    }
    {
        Command editId("edit-id InsertChildNodeId newInsertNodeId");
        emptyFileEditor->Handle(editId);
        assert(emptyFileEditor->GetDocument().root->GetChildren()[0]->GetId() == "newInsertNodeId");
        assert(emptyFileEditor->GetDocument().root->GetChildren()[1]->GetId() == "AppendChildNodeId");
        std::cout << "Passed: edit-id" << std::endl;
    }
    {
        Command editId("edit-id root newRoot");
        emptyFileEditor->Handle(editId);
        assert(emptyFileEditor->GetDocument().root->GetId() == "root");
        std::cout << "Passed: attempt to edit id of root" << std::endl;
    }
    {
        Command editText("edit-text AppendChildNodeId \"AppendChildNodeText\"");
        emptyFileEditor->Handle(editText);
        assert(emptyFileEditor->GetDocument().root->GetChildren()[1]->GetContent() == "AppendChildNodeText");
        std::cout << "Passed: edit-text" << std::endl;
    }
    {
        Command editText("edit-text root \"rootText\"");
        emptyFileEditor->Handle(editText);
        assert(emptyFileEditor->GetDocument().root->GetContent().empty());
        std::cout << "Passed: attempt to edit text of root" << std::endl;
    }
    {
        Command deleteNode("delete-element AppendChildNodeId");
        emptyFileEditor->Handle(deleteNode);
        assert(emptyFileEditor->GetDocument().root->GetChildren().size() == 1);
        std::cout << "Passed: delete-element" << std::endl;
    }
    {
        Command deleteNode("delete-element root");
        emptyFileEditor->Handle(deleteNode);
        assert(emptyFileEditor->GetDocument().root->GetId() == "root");
        std::cout << "Passed: attempt tot delete root" << std::endl;
    }
    {
        Command xmlTree("xml-tree");
        emptyFileEditor->Handle(xmlTree);
        std::cout << "Passed: xml-tree" << std::endl;
    }

    std::cout << "======== End of XML Editor Testing ========" << std::endl << std::endl;

}

void TestWorkspace() {
    std::cout << "======== Testing Workspace ========" << std::endl;

    Ref<Workspace> testWorkspace = CreateRef<Workspace>();
    testWorkspace->Init("", CreateRef<Statistics>());
    assert(testWorkspace->GetCurrentEditor() == nullptr);
    std::cout << "Passed: create empty workspace" << std::endl;

    Command loadCommand("load testfile/logstatedfile");
    testWorkspace->Handle(loadCommand);
    assert(testWorkspace->GetCurrentEditorIndex() == 0);
    assert(testWorkspace->GetLogMode() == LogMode::WithLog);
    std::cout << "Passed: Open existing file" << std::endl;

    Command initCommand("init text testfile/tempnewdir/workspacetempfile");
    testWorkspace->Handle(initCommand);
    assert(testWorkspace->GetCurrentEditorIndex() == 1);
    std::cout << "Passed: Init new file" << std::endl;

    Command saveCommand("save");
    testWorkspace->Handle(saveCommand);
    Command exitCommand("exit");
    testWorkspace->Handle(exitCommand);
    assert(std::filesystem::exists("data/.editor_workspace"));
    std::cout << "Passed: saving status of workspace" << std::endl;

    Command editorList("editor-list");
    testWorkspace->Handle(editorList);
    std::cout << "Passed: editor list" << std::endl;

    testWorkspace.reset();

    std::string inData = R"({
        "current_editor": 0,
        "editors": [
            {
                "log_mode": 1,
                "modified": false,
                "path": "testfile/tempnewdir/workspacetempfile"
            }
        ],
        "log_mode": 1
    })";

    Ref<Workspace> workspaceWithData = CreateRef<Workspace>();
    workspaceWithData->Init(inData, CreateRef<Statistics>());
    assert(workspaceWithData->GetCurrentEditorIndex() == 0);
    assert(workspaceWithData->GetLogMode() == LogMode::WithLog);
    std::cout << "Passed: workspace with init data" << std::endl;

    Command appendTextWithWrongWords("append \"Hello, my freind!\"");
    workspaceWithData->GetCurrentEditor()->Handle(appendTextWithWrongWords);
    Command spellCheck("spell-check");
    workspaceWithData->Handle(spellCheck);
    std::cout << "Passed: spell-check" << std::endl;

    // init XML with log
    Command initXML("init xml testfile/tempnewdir/tempEmptyXML with-log");
    workspaceWithData->Handle(initXML);
    assert(workspaceWithData->GetCurrentEditorIndex() == 1);
    // assert(std::filesystem::exists("testfile/tempnewdir/.tempEmptyXML.log"));
    std::cout << "Passed: Init xml with log" << std::endl;

    Command initXMLWithData("init xml testfile/testxml.xml");
    workspaceWithData->Handle(initXMLWithData);
    assert(workspaceWithData->GetCurrentEditorIndex() == 2);
    std::cout << "Passed: Init xml with data" << std::endl;

    workspaceWithData.reset();

    std::filesystem::remove("testfile/tempnewdir/workspacetempfile");
    std::filesystem::remove("testfile/tempnewdir/tempEmptyXML");
    std::filesystem::remove("testfile/tempnewdir/.workspacetempfile.log");
    std::filesystem::remove("testfile/tempnewdir/.tempEmptyXML.log");
    std::filesystem::remove("testfile/.emptyfile.log");
    std::filesystem::remove("testfile/.logstatedfile.log");
    std::filesystem::remove("testfile/.tempeditorfile.log");
    std::filesystem::remove("testfile/tempnewdir");
    std::filesystem::remove("data/.editor_workspace");
    std::filesystem::remove("data/.workspace.log");

    std::cout << "======== End of Workspace Testing ========" << std::endl << std::endl;
}