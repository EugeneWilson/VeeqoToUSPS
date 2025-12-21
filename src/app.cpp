#include "App.h"
#include "imgui.h"
#include "misc/cpp/imgui_stdlib.h"
#include "Veeqo.h"
#include "models.h"
#include "csv.h"
#include <iostream>
#include <fstream>
#include <print>

void App::Initialize() {
	m_Settings.LoadSettings();
}

void App::Render() {
	bool openSettings = false;
	if (ImGui::BeginMainMenuBar()) {
		if (ImGui::BeginMenu("File")) {
			if (ImGui::MenuItem("Settings"))
				openSettings = true;
			ImGui::EndMenu();
		}
		ImGui::EndMainMenuBar();
	}
	if (openSettings)
		ImGui::OpenPopup("SettingPopup");

	RenderSettingsWindow();

    ImGui::Begin("Orders");
	if (ImGui::Button("Refresh Orders")) {
		m_Orders = Veeqo::GetOrderList(m_Settings.VeeqoAPIKey);
	}
	if (ImGui::Button("Export to USPS CSV")) {
		std::ofstream out("USPS.csv");
		csv::Writer writer(out);
		writer.writeHeader(Order::csvHeader());
		for (const auto& order : m_Orders) {
			if (order.OrderStatus != "awaiting_fulfillment")
				continue;
			writer.writeRowFields(order.toCSVRow());
		}
		out.close();
	}
	if (!m_Orders.empty()) {
		for (size_t i = 0; i < m_Orders.size(); ++i) {
			ImGui::PushID(i);
			const auto& order = m_Orders[i];

			if (ImGui::Selectable(order.StoreOrderNumber.c_str(), m_SelectedOrderIndex == static_cast<int>(i))) {
				m_SelectedOrderIndex = static_cast<int>(i);
			}
			ImGui::PopID();
		}
	}
    ImGui::End();
	RenderOrderDetails();
}

void App::RenderOrderDetails() {
	ImGui::Begin("Order Details");
	if (m_SelectedOrderIndex == -1 || m_Orders.empty()) {
		ImGui::End();
		return;
	}
	ImGui::SetWindowFontScale(1.2f);
	auto& order = m_Orders[m_SelectedOrderIndex];

	ImGui::Text("Name: %s %s", order.DeliverTo.FirstName.c_str(), order.DeliverTo.LastName.c_str());
	if (order.DeliverTo.CompanyName) {
		ImGui::SameLine();
		ImGui::Text("Company Name: %s", order.DeliverTo.CompanyName.value().c_str());
	}
	ImGui::Text("Status: %s", order.OrderStatus.c_str());
	ImGui::Text("Platform: %s", order.StoreName.c_str());
	ImGui::SameLine();
	ImGui::Text("Order: %s", order.StoreOrderNumber.c_str());
	ImGui::Text("Address: %s", order.DeliverTo.AddressInfo.Address1.c_str());
	if (order.DeliverTo.AddressInfo.Address2) {
		ImGui::SameLine();
		ImGui::Text("Address 2: %s", order.DeliverTo.AddressInfo.Address2.value().c_str());
	}
	ImGui::Text("City: %s", order.DeliverTo.AddressInfo.City.c_str());
	ImGui::Text("State: %s", order.DeliverTo.AddressInfo.getStateCode().c_str());
	ImGui::Text("Zip: %s", order.DeliverTo.AddressInfo.getZipCode().c_str());
	ImGui::Text("Country: %s", order.DeliverTo.AddressInfo.getCountryCode().c_str());

	//ImGui::Text("Is cubic compatable: %s", order.PackageInfo.isCubicAvailable());
	
	ImGui::Text("Package size:");
	ImGui::SameLine(); HelpMarker("Size in inches. Length, Width, Height");
	ImGui::SameLine(); ImGui::InputFloat3("##", order.PackageInfo.SizeInInches);

	ImGui::Text("Package weight:");
	ImGui::SameLine(); HelpMarker("Weight in pounds");
	ImGui::SameLine(); ImGui::InputFloat("##", &order.PackageInfo.WeightInLbs);

	ImGui::Text("Service Type:");
	ImGui::SameLine(); ImGui::Combo("##Service Type", (int*)& order.PackageInfo.Service, Package::ServiceTypeStrings.data(), (int)Package::ServiceType::Count);

	ImGui::Text("Package Type:");
	ImGui::SameLine(); ImGui::Combo("##Package Type", (int*)&order.PackageInfo.Type, Package::PackageTypeStrings.data(), (int)Package::PackageType::Count);


	// List order details
	// Vec3 for x,y,z of package
	// Float for weight
	// CSV to USPS
	// Try USPS API?
	ImGui::End();
} 

void App::RenderSettingsWindow() {
	// Always center this window when appearing
	ImVec2 center = ImGui::GetMainViewport()->GetCenter();
	ImGui::SetNextWindowPos(center, ImGuiCond_Appearing, ImVec2(0.5f, 0.5f));

	static std::string StateCode;
	static std::string CountryCode;
	static std::string ZipCode;
	if (ImGui::BeginPopupModal("SettingPopup", NULL, ImGuiWindowFlags_AlwaysAutoResize)) {
		if (ImGui::IsWindowAppearing()) {
			StateCode = m_Settings.DefaultSender.AddressInfo.getStateCode();
			CountryCode = m_Settings.DefaultSender.AddressInfo.getCountryCode();
			ZipCode = m_Settings.DefaultSender.AddressInfo.getZipCode();
		}
		ImGui::Text("Veeqo API Key:"); 
		ImGui::InputText("##VeeqoAPIKey", &m_Settings.VeeqoAPIKey);
		ImGui::Separator();
		ImGui::Text("Default Sender Information:");
		ImGui::Text("Company Name:");
		ImGui::SameLine(); ImGui::InputText("##SellerCompany Name", &m_Settings.DefaultSender.CompanyName);
		ImGui::Text("Phone Number:");			
		ImGui::SameLine(); ImGui::InputText("##SellerPhone Number", &m_Settings.DefaultSender.PhoneNumber);
		ImGui::Text("Email:");					
		ImGui::SameLine(); ImGui::InputText("##SellerEmail", &m_Settings.DefaultSender.Email);
		ImGui::Text("Address Line 1:");			
		ImGui::SameLine(); ImGui::InputText("##SellerAddress Line 1", &m_Settings.DefaultSender.AddressInfo.Address1);
		ImGui::Text("City:");					
		ImGui::SameLine(); ImGui::InputText("##SellerCity", &m_Settings.DefaultSender.AddressInfo.City);
		ImGui::Text("State:");					
		ImGui::SameLine(); ImGui::InputText("##SellerState", &StateCode);
		ImGui::Text("Country:");				
		ImGui::SameLine(); ImGui::InputText("##SellerCountry", &CountryCode);
		ImGui::Text("ZIP Code:");				
		ImGui::SameLine(); ImGui::InputText("##SellerZIP Code", &ZipCode);

		if (ImGui::Button("Save")) {
			m_Settings.DefaultSender.AddressInfo.setStateCode(StateCode);
			m_Settings.DefaultSender.AddressInfo.setCountryCode(CountryCode);
			m_Settings.DefaultSender.AddressInfo.setZipCode(ZipCode);
			m_Settings.SaveSettings();
			ImGui::CloseCurrentPopup();
		}
		ImGui::EndPopup();
	}
}

void App::HelpMarker(const char* desc) {
	ImGui::TextDisabled("(?)");
	if (ImGui::IsItemHovered())
	{
		ImGui::BeginTooltip();
		ImGui::PushTextWrapPos(ImGui::GetFontSize() * 35.0f);
		ImGui::TextUnformatted(desc);
		ImGui::PopTextWrapPos();
		ImGui::EndTooltip();
	}
}

void Settings::SaveSettings() const {
	SaveSettings(DefaultSaveFilePath);
}

void Settings::SaveSettings(const std::string& filename) const {
	std::ofstream out(filename);
	if (!out.is_open()) {
		std::cerr << "Failed to open settings file for writing: " << filename << std::endl;
		return;
	}
	
	out << "VeeqoAPIKey=" << VeeqoAPIKey << "\n";
	out << "SendersCompanyName=" << DefaultSender.CompanyName << "\n";
	out << "SendersPhoneNumber=" << DefaultSender.PhoneNumber << "\n";
	out << "SendersEmail=" << DefaultSender.Email << "\n";
	out << "SendersAddress1=" << DefaultSender.AddressInfo.Address1 << "\n";
	out << "SendersCity=" << DefaultSender.AddressInfo.City << "\n";
	out << "SendersState=" << DefaultSender.AddressInfo.getStateCode() << "\n";
	out << "SendersCountry=" << DefaultSender.AddressInfo.getCountryCode() << "\n";
	out << "SendersZip=" << DefaultSender.AddressInfo.getZipCode() << "\n";

	out.close();
}

void Settings::LoadSettings() {
	LoadSettings(DefaultSaveFilePath);
}

void Settings::LoadSettings(const std::string& filename) {
	std::ifstream in(filename);
	if (!in.is_open()) {
		std::cerr << "Failed to open settings file for reading: " << filename << std::endl;
		return;
	}

	const std::unordered_map<std::string, std::function<void(const std::string&)>> setters = {
		{"VeeqoAPIKey", [this](const std::string& v) { VeeqoAPIKey = v; }},
		{"SendersCompanyName", [this](const std::string& v) { DefaultSender.CompanyName = v; }},
		{"SendersPhoneNumber", [this](const std::string& v) { DefaultSender.PhoneNumber = v; }},
		{"SendersEmail", [this](const std::string& v) { DefaultSender.Email = v; }},
		{"SendersAddress1", [this](const std::string& v) { DefaultSender.AddressInfo.Address1 = v; }},
		{"SendersCity", [this](const std::string& v) { DefaultSender.AddressInfo.City = v; }},
		{"SendersState", [this](const std::string& v) { DefaultSender.AddressInfo.setStateCode(v); }},
		{"SendersCountry", [this](const std::string& v) { DefaultSender.AddressInfo.setCountryCode(v); }},
		{"SendersZip", [this](const std::string& v) { DefaultSender.AddressInfo.setZipCode(v); }},
	};

	std::string line;
	while (std::getline(in, line)) {
		auto pos = line.find('=');
		if (pos == std::string::npos)
			continue;

		std::string key = line.substr(0, pos);
		std::string value = line.substr(pos + 1);
		if (key.empty() || value.empty()) {
			std::cerr << "Invalid line in settings file: " << line << std::endl;
			continue;
		}

		auto it = setters.find(key);
		if (it == setters.end()) {
			std::cerr << "Unknown setting key: " << key << std::endl;
			continue;
		}

		it->second(value);
	}

	in.close();
}
