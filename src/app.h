#pragma once
#include <vector>
#include <cstdlib>
#include <string>
#include "models.h"

struct Settings {
	Sender DefaultSender{};
	std::string VeeqoAPIKey;

	Settings() {
		char* envApiKey = nullptr;
		size_t len = 0;
		errno_t err = _dupenv_s(&envApiKey, &len, "VEEQO_API_KEY");
		if (!err && envApiKey) {
			VeeqoAPIKey = envApiKey;
		}
		free(envApiKey);
	}
	
	// TODO: Add std::expected for error handling instead of cerr
	void SaveSettings() const;
	void SaveSettings(const std::string& filename) const;
	void LoadSettings();
	void LoadSettings(const std::string& filename);

private:
	inline static constexpr const char* DefaultSaveFilePath = "settings.ini";

};

class App {
public:
	void Initialize();
    void Render();
    void RenderOrderDetails();
	void RenderSettingsWindow();
	void HelpMarker(const char* desc);

private:
	Settings m_Settings{};
	std::vector<Order> m_Orders;
	int m_SelectedOrderIndex = -1; 
};