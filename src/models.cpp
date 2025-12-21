#include "models.h"
#include "csv.h"
#include <chrono>
#include <format>

const std::unordered_map<std::string, std::string> StateAbbreviations = {
    {"alabama", "AL"},
    {"alaska", "AK"},
    {"arizona", "AZ"},
    {"arkansas", "AR"},
    {"american samoa", "AS"},
    {"california", "CA"},
    {"colorado", "CO"},
    {"connecticut", "CT"},
    {"delaware", "DE"},
    {"district of columbia", "DC"},
    {"florida", "FL"},
    {"georgia", "GA"},
    {"guam", "GU"},
    {"hawaii", "HI"},
    {"idaho", "ID"},
    {"illinois", "IL"},
    {"indiana", "IN"},
    {"iowa", "IA"},
    {"kansas", "KS"},
    {"kentucky", "KY"},
    {"louisiana", "LA"},
    {"maine", "ME"},
    {"maryland", "MD"},
    {"massachusetts", "MA"},
    {"michigan", "MI"},
    {"minnesota", "MN"},
    {"mississippi", "MS"},
    {"missouri", "MO"},
    {"montana", "MT"},
    {"nebraska", "NE"},
    {"nevada", "NV"},
    {"new hampshire", "NH"},
    {"new jersey", "NJ"},
    {"new mexico", "NM"},
    {"new york", "NY"},
    {"north carolina", "NC"},
    {"north dakota", "ND"},
    {"northern mariana islands", "MP"},
    {"ohio", "OH"},
    {"oklahoma", "OK"},
    {"oregon", "OR"},
    {"pennsylvania", "PA"},
    {"puerto rico", "PR"},
    {"rhode island", "RI"},
    {"south carolina", "SC"},
    {"south dakota", "SD"},
    {"tennessee", "TN"},
    {"texas", "TX"},
    {"trust territories", "TT"},
    {"utah", "UT"},
    {"vermont", "VT"},
    {"virgin islands", "VI"},
    {"virginia", "VA"},
    {"washington", "WA"},
    {"west virginia", "WV"},
    {"wisconsin", "WI"},
    {"wyoming", "WY"}
};

const std::unordered_map<std::string, std::string> CountryCodes = {
    {"united states", "US"},
    {"united states of america", "US"},
    {"usa", "US"},
    {"u s a", "US"},
    {"us", "US"},
    {"canada", "CA"},
    {"mexico", "MX"},
    // Will add more countries as/if needed
};

void Address::setStateCode(std::string state) {
	// If the state is already a 2-letter code, just use it directly
    if (state.length() == 2) {
        StateCode = state;
        return;
	}
    NormalizeString(state);
    if (StateAbbreviations.contains(state))
        StateCode = StateAbbreviations.at(state);
}

void Address::setCountryCode(std::string country) {
    NormalizeString(country);
    if (CountryCodes.contains(country))
        CountryCode = CountryCodes.at(country);
}

// TODO: If we start supporting international addresses, we may need to adjust this
void Address::setZipCode(std::string zip) {
	StripWhitespace(zip);
    ZipCode = zip;
}

void Address::NormalizeString(std::string& str) {
	StripWhitespace(str);
    ToLower(str);
}

void Address::StripWhitespace(std::string& str) {
    const auto first = str.find_first_not_of(" \t\n\r\f\v");
    if (first == std::string::npos) {
        str.clear();
        return;
    }
    const auto last = str.find_last_not_of(" \t\n\r\f\v");
    str = str.substr(first, last - first + 1);
}

void Address::ToLower(std::string& str) {
    std::transform(str.begin(), str.end(), str.begin(),
        [](unsigned char c) {
            if (std::isalnum(c))
                return static_cast<char>(std::tolower(c));
            return ' ';
        });
}

const char* Package::getServiceTypeString() const {
    return "Priority Mail";
    switch (Service) {
    case ServiceType::PriorityMail: return "Priority Mail";
    case ServiceType::PriorityMailExpress: return "Priority Mail Express";
    case ServiceType::PriorityMailCubic: return "Priority Mail Cubic";
    case ServiceType::GroundAdvantage: return "Ground Advantage";
    case ServiceType::GroundAdvantageCubic: return "Ground Advantage Cubic";
     default: throw std::runtime_error("Unknown service type");
    }
}
const char* Package::getPackageTypeString() const {
    return "Flat Rate Envelope";
    switch (Type) {
    case PackageType::FlatRateEnvelope: return "Flat Rate Envelope";
    case PackageType::PaddedFlatRateEnvelope: return "Padded Flat Rate Envelope";
    case PackageType::SmallFlatRateBox: return "Small Flat Rate Box";
    case PackageType::MediumFlatRateBox: return "Medium Flat Rate Box";
    case PackageType::LargeFlatRateBox: return "Large Flat Rate Box";
    case PackageType::CustomPackaging: return "Custom Packaging";
     default: throw std::runtime_error("Unknown package type");
    }
}

std::vector<std::string> Order::toCSVRow() const {
    std::vector<std::string> row;
	row.reserve(csvHeader().size());

    row.push_back(csv::fieldNumber(OrderID)); // Reference ID
	row.push_back(csv::field(getDateString())); // Shipping Date
	
	// Sender Info
	row.push_back(csv::field(SellerInfo.CompanyName)); // Sender Company/Org Name
	row.push_back(csv::field(SellerInfo.AddressInfo.Address1)); // Sender Address Line 1
	row.push_back(csv::field(SellerInfo.AddressInfo.City)); // Sender Address Town/City
	row.push_back(csv::field(SellerInfo.AddressInfo.getStateCode())); // Sender State
	row.push_back(csv::field(SellerInfo.AddressInfo.getCountryCode())); // Sender Country
	row.push_back(csv::field(SellerInfo.AddressInfo.getZipCode())); // Sender ZIP Code
	row.push_back(csv::field(SellerInfo.Email)); // Sender Email
	row.push_back(csv::field(SellerInfo.PhoneNumber)); // Sender Cell Phone

	// Recipient Info
	row.push_back(csv::field(DeliverTo.FirstName)); // Recipient First Name
	row.push_back(csv::field(DeliverTo.LastName)); // Recipient Last Name
	row.push_back(csv::field(DeliverTo.CompanyName)); // Recipient Company / Org Name
	row.push_back(csv::field(DeliverTo.AddressInfo.Address1)); // Recipient Address Line 1
	row.push_back(csv::field(DeliverTo.AddressInfo.Address2)); // Recipient Address Line 2
	row.push_back(csv::field(DeliverTo.AddressInfo.City)); // Recipient Town/City
	row.push_back(csv::field(DeliverTo.AddressInfo.getStateCode())); // Recipient State
	row.push_back(csv::field(DeliverTo.AddressInfo.getZipCode())); // Recipient ZIP Code
	row.push_back(csv::field(DeliverTo.AddressInfo.getCountryCode())); // Recipient Country

	// Package Info
	row.push_back(csv::field(PackageInfo.getServiceTypeString())); // Service Type
	row.push_back(csv::field(PackageInfo.getPackageTypeString())); // Package Type
	row.push_back(csv::fieldNumber(PackageInfo.getWeightLbs())); // Package Weight (lb)
	row.push_back(csv::fieldNumber(PackageInfo.getWeightOz())); // Package Weight (oz)
	row.push_back(csv::fieldNumber(static_cast<uint16_t>(std::round(PackageInfo.SizeInInches[0])))); // Length
	row.push_back(csv::fieldNumber(static_cast<uint16_t>(std::round(PackageInfo.SizeInInches[1])))); // Width
	row.push_back(csv::fieldNumber(static_cast<uint16_t>(std::round(PackageInfo.SizeInInches[2])))); // Height
	row.push_back(csv::fieldNumber(getInsuranceValue())); // Insured Value

	return row;
}

std::string Order::getDateString() const {
    using namespace std::chrono;

    auto today = floor<days>(system_clock::now());
    sys_days todaySysDay{ today };

    sys_days shipSysDay = todaySysDay + days{ DaysToShip };
	year_month_day shipYMD{ shipSysDay };

    // Format MM/DD/YYYY
    return std::format("{:%m/%d/%Y}", shipYMD);
}

bool Package::isCubicAvailable() const {
    // Cubic pricing is available for packages that meet the following criteria:
    // - Maximum length, width, height: 18 inches
    // - Maximum weight: 20 lbs
    // - Maximum cubic volume: 1 cubic foot
	constexpr float maxDimension = 18.0f; // inches
	constexpr float maxWeight = 20.0f; // lbs
	constexpr float maxCubicVolume = 1728.0f; // cubic inches (1 cubic foot)
    float length = SizeInInches[0];
    float width = SizeInInches[1];
    float height = SizeInInches[2];
    if (length > maxDimension || width > maxDimension || height > maxDimension) {
        return false;
    }
    if (WeightInLbs > maxWeight) {
        return false;
    }
    float cubicVolume = length * width * height;
    if (cubicVolume > maxCubicVolume) {
        return false;
    }
	return true;
    
}