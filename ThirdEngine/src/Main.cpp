#include "Core/Engine.h"

int main(int argc, char* argv[])
{
	Third::ThirdEngine engine;

	engine.Init();
	engine.Run();
	engine.Cleanup();

	return 0;
}