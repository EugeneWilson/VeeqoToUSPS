#pragma once
#include <json.hpp>
#include <optional>
#include <string>
#include <cstdint>
#include <unordered_map>
#include <string_view>
#include <vector>
#include <cmath>
#include <algorithm>
#include <array>

using nlohmann::json;

// Lowercase state names for easier matching
extern const std::unordered_map<std::string, std::string> StateAbbreviations;

// Mapping of common country names to their ISO code
extern const std::unordered_map<std::string, std::string> CountryCodes;

struct Address {
public:
    std::string Address1;
    std::optional<std::string> Address2;
    std::string City;

    void setStateCode(std::string state);
	void setCountryCode(std::string country);
    void setZipCode(std::string zip);
	std::string getZipCode() const { return ZipCode; }
	std::string getStateCode() const { return StateCode; }
	std::string getCountryCode() const { return CountryCode; }

private:
    std::string ZipCode;
    std::string StateCode;
    std::string CountryCode;

    void NormalizeString(std::string& str);
    void StripWhitespace(std::string& str);
	void ToLower(std::string& str);
};

struct Customer {
    std::string FirstName;
    std::string LastName;
    std::optional<std::string> CompanyName;
    std::optional<std::string> PhoneNumber;
    std::optional<std::string> Email;
    Address AddressInfo;
};

// Assumes sender is a business
struct Sender {
    std::string CompanyName;
    std::string PhoneNumber;
    std::string Email;
    Address AddressInfo;
};

struct Package {

    enum class PackageType : size_t {
        CustomPackaging,
        SmallFlatRateBox,
        MediumFlatRateBox,
        LargeFlatRateBox,
        FlatRateEnvelope,
        PaddedFlatRateEnvelope,
		Count
    };

    enum class ServiceType : size_t {
        GroundAdvantage,
        GroundAdvantageCubic,
        PriorityMail,
        PriorityMailExpress,
        PriorityMailCubic,
		Count
    };

    inline constexpr static std::array<const char *, static_cast<size_t>(ServiceType::Count)> ServiceTypeStrings = {
        "Ground Advantage",
        "Ground Advantage Cubic",
        "Priority Mail",
        "Priority Mail Express",
        "Priority Mail Cubic"
	};

    inline constexpr static std::array<const char*, static_cast<size_t>(PackageType::Count)> PackageTypeStrings = {
        "Custom Packaging",
        "Small Flat Rate Box",
        "Medium Flat Rate Box",
        "Large Flat Rate Box",
        "Flat Rate Envelope",
        "Padded Flat Rate Envelope"
    };

    float SizeInInches[3] = { 0.0f, 0.0f, 0.0f }; // Length, Width, Height
    float WeightInLbs = 0.0f;
    ServiceType Service;
    PackageType Type;

    const char* getServiceTypeString() const;
    const char* getPackageTypeString() const;
    uint16_t getWeightLbs() const { return static_cast<uint16_t>(WeightInLbs); }
	// Get the weight in ounces (0-15)
    uint16_t getWeightOz() const { return static_cast<uint16_t>(std::round(std::clamp((WeightInLbs - getWeightLbs()) * 16, 0.0f, 15.999f))); }
	// Ensures that the package meets cubic pricing requirements
    bool isCubicAvailable() const;
};

struct Order {
    uint64_t OrderID{};
    std::string OrderStatus;
    Customer DeliverTo;
    Sender SellerInfo;
    double SubtotalPrice = 0.0f;
    Package PackageInfo;
	std::string StoreName; // e.g eBay/Shopify/Amazon
    std::string StoreOrderNumber;
	uint8_t DaysToShip = 1;

    static const std::vector<std::string_view>& csvHeader() {
        static const std::vector<std::string_view> header = {
            "Reference ID", // ID that goes on the label
            "Shipping Date",

            // Sender Info
            "Sender Company/Org Name",
            "Sender Address Line 1",
            "Sender Address Town/City",
            "Sender State",
            "Sender Country",
            "Sender ZIP Code",
            "Sender Email",
            "Sender Cell Phone",

            // Recipient Info
            "Recipient First Name",
            "Recipient Last Name",
            "Recipient Company / Org Name",
            "Recipient Address Line 1",
            "Recipient Address Line 2",
            "Recipient Town/City",
            "Recipient State",
            "Recipient ZIP Code",
            "Recipient Country",

            // Package Info
            "Service Type",
            "Package Type",
            "Package Weight (lb)",
            "Package Weight (oz)",
            "Length",
            "Width",
            "Height",
            "Insured Value"
        };
		return header;
    }

	float getInsuranceValue() const { return std::clamp(InsuranceValue, 0.0f, 100.0f); }
    std::vector<std::string> toCSVRow() const;
	std::string getDateString() const;

private:
    // For now clamped to the $100 free insurance limit
    float InsuranceValue = 0.0f;
};

template <class T>
inline void get_optional(const json& j, const char* key, std::optional<T>& out) {
    auto it = j.find(key);
    if (it != j.end() && !it->is_null()) out = it->get<T>();
    else out.reset();
}

// Change if we need to support international addresses
inline void from_json(const json& j, Address& a) {
    j.at("address1").get_to(a.Address1);
    get_optional(j, "address2", a.Address2);
    j.at("city").get_to(a.City);
	auto state = j.at("state").get<std::string>();
	a.setStateCode(state);
    auto zip = j.at("zip").get<std::string>();
    a.setZipCode(zip);
	auto country = j.at("country").get<std::string>();
	a.setCountryCode(country);
}

inline void from_json(const json& j, Customer& c) {
    j.at("first_name").get_to(c.FirstName);
    j.at("last_name").get_to(c.LastName);
    get_optional(j, "company", c.CompanyName);
    get_optional(j, "phone", c.PhoneNumber);
    get_optional(j, "email", c.Email);

    from_json(j, c.AddressInfo);
}

inline void from_json(const json& j, Order& o) {
    j.at("id").get_to(o.OrderID);
    j.at("status").get_to(o.OrderStatus);
    j.at("subtotal_price").get_to(o.SubtotalPrice);
    j.at("deliver_to").get_to(o.DeliverTo);
    j.at("number").get_to(o.StoreOrderNumber);
    j.at("channel").at("type_code").get_to(o.StoreName);
}
