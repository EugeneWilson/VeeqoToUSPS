#pragma once
#include "models.h"
#include <vector>

namespace Veeqo {
	std::vector<Order> GetOrderList(const std::string& ApiKey);
}