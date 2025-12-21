#pragma once
#include <string>
#include <string_view>
#include <optional>
#include <vector>
#include <ostream>

namespace csv {

	inline std::string escape(std::string_view s) {
		bool needQuotes = false;
		if (s.find_first_of(",\"\r\n") == std::string_view::npos)
			return std::string(s);

		std::string out;
		out.reserve(s.size() + 2);
		out.push_back('"');
		for (char c : s) {
			if (c == '"') 
				out.push_back('"'); // Escape double quotes by doubling them
			out.push_back(c);
		}
		out.push_back('"');
		return out;
	}

	inline std::string field(const std::optional<std::string>& v) {
		return v ? escape(*v) : std::string{};
	}
	inline std::string field(const std::string& v) {
		return escape(v);
	}
	inline std::string field(const std::string_view v) {
		return escape(v);
	}
	inline std::string field(const char* v) {
			return escape(v);
	}

	template <class T>
	inline std::string fieldNumber(T v) {
		std::ostringstream oss;
		oss << v;
		return oss.str();
	}

	class Writer {
	public:
		explicit Writer(std::ostream& out) : m_out(out) {}

		void writeHeader(const std::vector<std::string_view>& cols) {
			writeRow(cols);
		}

		void writeRow(const std::vector<std::string_view>& cols) {
			for (size_t i = 0; i < cols.size(); i++) {
				if (i) m_out << ',';
				m_out << escape(cols[i]);
			}
			m_out << "\n";
		}

		void writeRowFields(const std::vector<std::string>& fields) {
			for (size_t i = 0; i < fields.size(); i++) {
				if (i) m_out << ',';
				// fields are assumed already-escaped or numeric
				m_out << fields[i];
			}
			m_out << "\n";
		}

	private:
		std::ostream& m_out;
	};
}