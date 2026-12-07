#pragma once

#include <deque>
#include <functional>
#include <fmt/core.h>

struct DeletionQueue
{
	std::deque<std::function<void()>> deletors;

	void PushFunction(std::function<void()>&& function) {
		deletors.push_back(function);
	}

	void Flush()
	{
		// reverse itrate the deletion queue to execute all the functions
		for (auto it = deletors.rbegin(); it != deletors.rend(); it++) {
			(*it)(); // call functors
		}

		deletors.clear();
	}

	void PrintContents() {
		fmt::print("Deletion Queue Contents:\n");
		fmt::print("Total number of deletion functions: {}\n", deletors.size());

		for (size_t i = 0; i < deletors.size(); ++i) {
			fmt::print("Deletion Function [{}]: {}\n",
				i,
				typeid(deletors[i]).name()
			);
		}
	}
};