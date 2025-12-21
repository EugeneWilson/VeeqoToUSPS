#define CPPHTTPLIB_OPENSSL_SUPPORT
#include "httplib.h"
#include "json.hpp"
#include "Veeqo.h"
#include <cstdlib>

namespace Veeqo {

std::vector<Order> GetOrderList(const std::string& ApiKey) {
	std::vector<Order> orders;
	httplib::SSLClient cli("api.veeqo.com");
	cli.set_default_headers({
		{"x-api-key", ApiKey},
		{"accept", "application/json"}
	});

	auto res = cli.Get("/orders");
	std::cout << res->status << std::endl;
	if (res && res->status == 200) {
		// Parse the JSON response
		auto json = nlohmann::json::parse(res->body);
		for (const auto& item : json) {   // <-- iterate the top-level array
			Order order;
			item.get_to(order);
			orders.push_back(std::move(order));
		}
	}
	return orders;
}
}
