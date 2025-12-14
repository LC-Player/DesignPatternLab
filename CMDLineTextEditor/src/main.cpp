#include "Application.h"
#include "Components/XMLEditor.h"
#ifdef PLATFORM_WINDOWS
	#include "Windows.h"
#endif
#ifdef _DEBUG
#include "test.h"
#endif

#if 1
int main(int argc, char** argv) {
#ifdef PLATFORM_WINDOWS
	system("chcp 65001 > nul");
#endif

#ifdef _DEBUG
	mainTest();
#endif

	auto application = CreateScope<Application>();
	application->Init();
	application->Run();
	return 0;
}
#else

int main() {
	std::string fileContent = R"(
<?xml version="1.0" encoding="UTF-8"?>
<bookstore id="root">
    <book id="book1" category="COOKING">
        <title id="title1" lang="en">Everyday Italian</title>
    </book>
    <book id="bookshelf" category="CS">
        <title id="book1" lang="zh">Zhong Wen Shu</title>
        <title id="book2" lang="fr">French book</title>
        <title id="book3" lang="jp">Nihon Computers</title>
    </book>
</bookstore>
)";
	auto xmlDocument = XMLDocument(fileContent);
	std::cout << xmlDocument.ToString();
	std::ostringstream ss;
	xmlDocument
	return 0;
}
#endif