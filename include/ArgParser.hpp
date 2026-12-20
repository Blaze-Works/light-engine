#pragma once

#include <iomanip>
#include <iostream>
#include <sstream>
#include <stdexcept>
#include <string>
#include <unordered_map>
#include <vector>

namespace bl {

class ArgParser {
  public:
	ArgParser() = default;
	struct OptionSpec {
		std::string longName;
		std::string shortName;
		std::string description;
		bool        takesValue = false;
		bool        required   = false;
		std::string defaultValue;
	};

	ArgParser &addOption(const std::string &longName,
	                     const std::string &shortName,
	                     const std::string &description,
	                     bool               takesValue   = false,
	                     bool               required     = false,
	                     const std::string &defaultValue = "") {
		_specs.push_back({longName, shortName, description, takesValue, required, defaultValue});
		if (!shortName.empty())
			_shortToLong[shortName] = longName;
		if (!defaultValue.empty())
			_options[longName].push_back(defaultValue);

		return *this;
	}

	void parse(int argc, char **argv) {
		for (int i = 1; i < argc; ++i) {
			std::string arg = argv[i];

			if (arg == "--") {
				for (++i; i < argc; ++i)
					positional.push_back(argv[i]);
				break;
			}

			if (arg.rfind("--", 0) == 0) {
				auto        eq  = arg.find('=');
				std::string key = arg.substr(2, eq == std::string::npos ? std::string::npos : eq - 2);
				key             = resolveAlias(key);

				if (eq != std::string::npos) {
					addValue(key, arg.substr(eq + 1));
				} else if (i + 1 < argc && !isOptionLike(argv[i + 1])) {
					addValue(key, argv[++i]);
				} else {
					addValue(key, "true");
				}
			} else if (arg.rfind("-", 0) == 0 && arg.size() > 1) {
				std::string key = arg.substr(1);
				if (key.size() == 1) {
					key = resolveAlias(key);
					if (i + 1 < argc && !isOptionLike(argv[i + 1])) {
						addValue(key, argv[++i]);
					} else {
						addValue(key, "true");
					}
				} else {
					for (char c : key) {
						addValue(resolveAlias(std::string(1, c)), "true");
					}
				}
			} else {
				positional.push_back(arg);
			}
		}

		applyDefaultsAndChecks();
	}

	bool has(const std::string &key) const {
		return _options.find(resolveAlias(key)) != _options.end();
	}

	std::string get(const std::string &key, const std::string &def = "") const {
		auto it = _options.find(resolveAlias(key));
		if (it == _options.end() || it->second.empty())
			return def;
		return it->second.back();
	}

	bool getBool(const std::string &key, bool def = false) const {
		auto it = _options.find(resolveAlias(key));
		if (it == _options.end() || it->second.empty())
			return def;
		const std::string &v = it->second.back();
		return v == "1" || v == "true" || v == "yes" || v == "on";
	}

	template <typename T>
	T getAs(const std::string &key, const T &def = T{}) const {
		auto it = _options.find(resolveAlias(key));
		if (it == _options.end() || it->second.empty())
			return def;
		std::istringstream iss(it->second.back());
		T                  value{};
		iss >> value;
		return iss.fail() ? def : value;
	}

	void printHelp(std::ostream &os, const std::string &programName) const {
		os << "Usage: " << programName << " [options] [args]\n\nOptions:\n";
		for (const auto &s : _specs) {
			os << "  -" << std::left << std::setw(3) << s.shortName
			   << " --" << std::setw(12) << s.longName
			   << s.description;
			if (s.required)
				os << " (required)";
			if (!s.defaultValue.empty())
				os << " [default: " << s.defaultValue << "]";
			os << "\n";
		}
	}

	std::vector<std::string> positional;

  private:
	std::vector<OptionSpec>                                   _specs;
	std::unordered_map<std::string, std::string>              _shortToLong;
	std::unordered_map<std::string, std::vector<std::string>> _options;

	std::string resolveAlias(const std::string &key) const {
		auto it = _shortToLong.find(key);
		return it != _shortToLong.end() ? it->second : key;
	}

	void addValue(const std::string &key, const std::string &value) {
		_options[key].push_back(value);
	}

	bool isOptionLike(const std::string &s) const {
		return !s.empty() && s[0] == '-';
	}

	void applyDefaultsAndChecks() {
		for (const auto &s : _specs) {
			if (!s.defaultValue.empty() && !has(s.longName)) {
				_options[s.longName].push_back(s.defaultValue);
			}
			if (s.required && !has(s.longName)) {
				throw std::runtime_error("Missing required option: --" + s.longName);
			}
		}
	}
};

} // namespace bl
