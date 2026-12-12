/*****************************************************************************/
// Copyright (c) 2020-2026 Yuji KOGUMA
// Released under the MIT license
// https://opensource.org/licenses/mit-license.php
/*****************************************************************************/
#ifndef PRINTEMPS_UTILITY_ARGPARSER_H__
#define PRINTEMPS_UTILITY_ARGPARSER_H__

namespace printemps::utility {
/*****************************************************************************/
class ArgParser {
   public:
    enum class ParseStatus {
        Success,
        HelpRequested,
        VersionRequested,
    };

    using DynamicOptionHandler = std::function<bool(
        const std::string &, const std::optional<std::string> &,
        const std::function<std::string(void)> &)>;

   private:
    struct OptionSpecification {
        std::vector<std::string>                 names;
        std::string                              value_name;
        std::string                              help;
        std::string                              default_label;
        std::string                              group;
        bool                                     takes_value  = false;
        bool                                     is_specified = false;
        std::vector<std::string>                 excludes;
        std::function<void(const std::string &)> on_value;
        std::function<void(void)>                on_flag;
        std::vector<std::function<void(const std::string &)>> validators;
    };

    struct PositionalSpecification {
        std::string                              name;
        std::string                              help;
        bool                                     required     = false;
        bool                                     is_specified = false;
        bool                                     is_numeric   = false;
        std::function<void(const std::string &)> on_value;
        std::vector<std::function<void(const std::string &)>> validators;
    };

    struct HelpNoteSpecification {
        std::string group;
        std::string label;
        std::string help;
    };

    std::string                          m_program_name;
    std::string                          m_resolved_program_name;
    std::string                          m_version;
    std::string                          m_header;
    bool                                 m_enable_help;
    bool                                 m_enable_version;
    std::size_t                          m_line_width;
    std::size_t                          m_description_indent;
    std::vector<OptionSpecification>     m_options;
    std::vector<PositionalSpecification> m_positionals;
    std::vector<HelpNoteSpecification>   m_help_notes;
    DynamicOptionHandler                 m_dynamic_option_handler;

    static constexpr std::size_t DEFAULT_LINE_WIDTH         = 80;
    static constexpr std::size_t DEFAULT_DESCRIPTION_INDENT = 26;

    /*************************************************************************/
    static inline std::string extract_program_name(const std::string &a_PATH) {
        if (a_PATH.empty()) {
            return "";
        }
        const auto POSITION = a_PATH.find_last_of("/\\");
        if (POSITION == std::string::npos) {
            return a_PATH;
        }
        return a_PATH.substr(POSITION + 1);
    }

   public:
    /*************************************************************************/
    static inline int parse_integer(const std::string &a_VALUE,
                                    const std::string &a_OPTION_NAME) {
        try {
            std::size_t position = 0;
            const int   RESULT   = std::stoi(a_VALUE, &position);
            if (position != a_VALUE.size()) {
                throw std::invalid_argument("trailing characters");
            }
            return RESULT;
        } catch (const std::exception &) {
            throw std::runtime_error(utility::format_error_location(
                __FILE__, __LINE__, __func__,
                "Invalid integer value for " + a_OPTION_NAME + ": '" + a_VALUE +
                    "'."));
        }
    }

    /*************************************************************************/
    static inline int64_t parse_integer64(const std::string &a_VALUE,
                                          const std::string &a_OPTION_NAME) {
        try {
            std::size_t     position = 0;
            const long long RESULT   = std::stoll(a_VALUE, &position);
            if (position != a_VALUE.size()) {
                throw std::invalid_argument("trailing characters");
            }
            return static_cast<int64_t>(RESULT);
        } catch (const std::exception &) {
            throw std::runtime_error(utility::format_error_location(
                __FILE__, __LINE__, __func__,
                "Invalid 64-bit integer value for " + a_OPTION_NAME + ": '" +
                    a_VALUE + "'."));
        }
    }

    /*************************************************************************/
    static inline double parse_double(const std::string &a_VALUE,
                                      const std::string &a_OPTION_NAME) {
        try {
            std::size_t  position = 0;
            const double RESULT   = std::stod(a_VALUE, &position);
            if (position != a_VALUE.size()) {
                throw std::invalid_argument("trailing characters");
            }
            return RESULT;
        } catch (const std::exception &) {
            throw std::runtime_error(utility::format_error_location(
                __FILE__, __LINE__, __func__,
                "Invalid floating-point value for " + a_OPTION_NAME + ": '" +
                    a_VALUE + "'."));
        }
    }

    /*************************************************************************/
    static inline bool parse_boolean(const std::string &a_VALUE,
                                     const std::string &a_OPTION_NAME) {
        std::string lowercase = a_VALUE;
        std::transform(lowercase.begin(), lowercase.end(), lowercase.begin(),
                       [](const unsigned char a_CHARACTER) {
                           return static_cast<char>(std::tolower(a_CHARACTER));
                       });
        if (lowercase == "true" || lowercase == "1" || lowercase == "yes" ||
            lowercase == "on") {
            return true;
        }
        if (lowercase == "false" || lowercase == "0" || lowercase == "no" ||
            lowercase == "off") {
            return false;
        }
        throw std::runtime_error(utility::format_error_location(
            __FILE__, __LINE__, __func__,
            "Invalid boolean value for " + a_OPTION_NAME + ": '" + a_VALUE +
                "'. Expected true or false."));
    }

    /*************************************************************************/
    static inline bool is_negative_number_token(const std::string &a_TOKEN) {
        if (a_TOKEN.size() < 2 || a_TOKEN[0] != '-') {
            return false;
        }
        if (!(std::isdigit(static_cast<unsigned char>(a_TOKEN[1])) ||
              (a_TOKEN[1] == '.' && a_TOKEN.size() >= 3 &&
               std::isdigit(static_cast<unsigned char>(a_TOKEN[2]))))) {
            return false;
        }
        try {
            std::size_t position = 0;
            (void)std::stod(a_TOKEN, &position);
            return position == a_TOKEN.size();
        } catch (const std::exception &) {
            return false;
        }
    }

    /*************************************************************************/
    static inline std::string format_number(const double a_VALUE) {
        std::ostringstream output_stream;
        output_stream << a_VALUE;
        return output_stream.str();
    }

   private:
    /*************************************************************************/
    inline std::optional<std::size_t> find_option_index(
        const std::string &a_NAME) const {
        for (std::size_t i = 0; i < m_options.size(); i++) {
            for (const auto &name : m_options[i].names) {
                if (name == a_NAME) {
                    return i;
                }
            }
        }
        return std::nullopt;
    }

    /*************************************************************************/
    static inline std::string format_option_label(
        const OptionSpecification &a_SPECIFICATION) {
        std::ostringstream output_stream;
        for (std::size_t i = 0; i < a_SPECIFICATION.names.size(); i++) {
            if (i > 0) {
                output_stream << ", ";
            }
            output_stream << a_SPECIFICATION.names[i];
        }
        if (a_SPECIFICATION.takes_value &&
            !a_SPECIFICATION.value_name.empty()) {
            output_stream << " " << a_SPECIFICATION.value_name;
        }
        return output_stream.str();
    }

    /*************************************************************************/
    static inline std::vector<std::string> wrap_text(
        const std::string &a_TEXT, const std::size_t a_MAXIMUM_WIDTH) {
        std::vector<std::string> lines;
        const std::size_t WIDTH = std::max<std::size_t>(a_MAXIMUM_WIDTH, 10);

        std::istringstream paragraph_stream(a_TEXT);
        std::string        paragraph;
        while (std::getline(paragraph_stream, paragraph, '\n')) {
            std::istringstream word_stream(paragraph);
            std::string        word;
            std::string        current_line;
            while (word_stream >> word) {
                if (current_line.empty()) {
                    current_line = word;
                } else if (current_line.size() + 1 + word.size() <= WIDTH) {
                    current_line += " " + word;
                } else {
                    lines.push_back(current_line);
                    current_line = word;
                }
            }
            if (!current_line.empty() || paragraph.empty()) {
                lines.push_back(current_line);
            }
        }
        if (lines.empty()) {
            lines.emplace_back("");
        }
        return lines;
    }

    /*************************************************************************/
    inline std::string format_entry(const std::string &a_LABEL,
                                    const std::string &a_DESCRIPTION) const {
        const std::string LEFT = "  " + a_LABEL;
        const std::size_t DESCRIPTION_INDENT =
            std::min(m_description_indent,
                     m_line_width > 20 ? m_line_width - 20 : m_line_width);
        const std::size_t DESCRIPTION_WIDTH =
            (m_line_width > DESCRIPTION_INDENT)
                ? (m_line_width - DESCRIPTION_INDENT)
                : 20;
        const std::string INDENT_PADDING(DESCRIPTION_INDENT, ' ');

        std::ostringstream output_stream;
        if (a_DESCRIPTION.empty()) {
            output_stream << LEFT << "\n";
            return output_stream.str();
        }

        const auto WRAPPED = wrap_text(a_DESCRIPTION, DESCRIPTION_WIDTH);
        if (LEFT.size() + 2 <= DESCRIPTION_INDENT) {
            output_stream << LEFT
                          << std::string(DESCRIPTION_INDENT - LEFT.size(), ' ')
                          << WRAPPED[0] << "\n";
            for (std::size_t i = 1; i < WRAPPED.size(); i++) {
                output_stream << INDENT_PADDING << WRAPPED[i] << "\n";
            }
        } else {
            output_stream << LEFT << "\n";
            for (const auto &line : WRAPPED) {
                output_stream << INDENT_PADDING << line << "\n";
            }
        }
        return output_stream.str();
    }

   public:
    /*************************************************************************/
    class OptionBuilder {
       private:
        ArgParser  *m_parser_ptr;
        std::size_t m_index;

        /*********************************************************************/
        inline OptionSpecification &specification(void) {
            return m_parser_ptr->m_options[m_index];
        }

       public:
        /*********************************************************************/
        OptionBuilder(ArgParser *a_parser_ptr, const std::size_t a_INDEX)
            : m_parser_ptr(a_parser_ptr), m_index(a_INDEX) {
        }

        /*********************************************************************/
        inline OptionBuilder &aliases(
            const std::initializer_list<std::string> a_ALIASES) {
            for (const auto &alias : a_ALIASES) {
                this->specification().names.push_back(alias);
            }
            return *this;
        }

        /*********************************************************************/
        inline OptionBuilder &value_name(const std::string &a_VALUE_NAME) {
            this->specification().value_name = a_VALUE_NAME;
            return *this;
        }

        /*********************************************************************/
        inline OptionBuilder &help(const std::string &a_HELP) {
            this->specification().help = a_HELP;
            return *this;
        }

        /*********************************************************************/
        inline OptionBuilder &default_label(const std::string &a_LABEL) {
            this->specification().default_label = a_LABEL;
            return *this;
        }

        /*********************************************************************/
        inline OptionBuilder &group(const std::string &a_GROUP) {
            this->specification().group = a_GROUP;
            return *this;
        }

        /*********************************************************************/
        inline OptionBuilder &excludes(const std::string &a_OTHER_NAME) {
            this->specification().excludes.push_back(a_OTHER_NAME);
            return *this;
        }

        /*********************************************************************/
        inline OptionBuilder &action(std::function<void(void)> a_action) {
            this->specification().on_flag = std::move(a_action);
            return *this;
        }

        /*********************************************************************/
        inline OptionBuilder &action(
            std::function<void(const std::string &)> a_action) {
            this->specification().on_value = std::move(a_action);
            return *this;
        }

        /*********************************************************************/
        inline OptionBuilder &bind(bool &a_target) {
            this->specification().on_flag = [&a_target](void) {
                a_target = true;
            };
            return *this;
        }

        /*********************************************************************/
        inline OptionBuilder &bind(std::string &a_target) {
            this->specification().on_value =
                [&a_target](const std::string &a_VALUE) { a_target = a_VALUE; };
            return *this;
        }

        /*********************************************************************/
        inline OptionBuilder &bind(std::optional<std::string> &a_target) {
            this->specification().on_value =
                [&a_target](const std::string &a_VALUE) { a_target = a_VALUE; };
            return *this;
        }

        /*********************************************************************/
        inline OptionBuilder &bind(int &a_target) {
            const std::string NAME = this->specification().names.front();
            this->specification().on_value =
                [&a_target, NAME](const std::string &a_VALUE) {
                    a_target = ArgParser::parse_integer(a_VALUE, NAME);
                };
            return *this;
        }

        /*********************************************************************/
        inline OptionBuilder &bind(std::optional<int> &a_target) {
            const std::string NAME = this->specification().names.front();
            this->specification().on_value =
                [&a_target, NAME](const std::string &a_VALUE) {
                    a_target = ArgParser::parse_integer(a_VALUE, NAME);
                };
            return *this;
        }

        /*********************************************************************/
        inline OptionBuilder &bind(double &a_target) {
            const std::string NAME = this->specification().names.front();
            this->specification().on_value =
                [&a_target, NAME](const std::string &a_VALUE) {
                    a_target = ArgParser::parse_double(a_VALUE, NAME);
                };
            return *this;
        }

        /*********************************************************************/
        inline OptionBuilder &bind(std::optional<double> &a_target) {
            const std::string NAME = this->specification().names.front();
            this->specification().on_value =
                [&a_target, NAME](const std::string &a_VALUE) {
                    a_target = ArgParser::parse_double(a_VALUE, NAME);
                };
            return *this;
        }

        /*********************************************************************/
        template <class T_Value, class T_Converter>
        inline OptionBuilder &bind(T_Value &a_target, T_Converter a_converter) {
            this->specification().on_value =
                [&a_target, converter = std::move(a_converter)](
                    const std::string &a_VALUE) {
                    a_target = converter(a_VALUE);
                };
            return *this;
        }

        /*********************************************************************/
        template <class T_Value, class T_Converter>
        inline OptionBuilder &bind(std::optional<T_Value> &a_target,
                                   T_Converter             a_converter) {
            this->specification().on_value =
                [&a_target, converter = std::move(a_converter)](
                    const std::string &a_VALUE) {
                    a_target = converter(a_VALUE);
                };
            return *this;
        }

        /*********************************************************************/
        inline OptionBuilder &validate(
            std::function<void(const std::string &)> a_validator) {
            this->specification().validators.push_back(std::move(a_validator));
            return *this;
        }

        /*********************************************************************/
        inline OptionBuilder &min(const int a_MIN) {
            const std::string NAME = this->specification().names.front();
            return this->validate([NAME, a_MIN](const std::string &a_VALUE) {
                const int VALUE = ArgParser::parse_integer(a_VALUE, NAME);
                if (VALUE < a_MIN) {
                    throw std::runtime_error(utility::format_error_location(
                        __FILE__, __LINE__, __func__,
                        "Value for " + NAME +
                            " must be >= " + std::to_string(a_MIN) +
                            " (got: '" + a_VALUE + "')."));
                }
            });
        }

        /*********************************************************************/
        inline OptionBuilder &min(const double a_MIN) {
            const std::string NAME = this->specification().names.front();
            return this->validate([NAME, a_MIN](const std::string &a_VALUE) {
                const double VALUE = ArgParser::parse_double(a_VALUE, NAME);
                if (!std::isfinite(VALUE) || VALUE < a_MIN) {
                    throw std::runtime_error(utility::format_error_location(
                        __FILE__, __LINE__, __func__,
                        "Value for " + NAME +
                            " must be >= " + ArgParser::format_number(a_MIN) +
                            " (got: '" + a_VALUE + "')."));
                }
            });
        }

        /*********************************************************************/
        inline OptionBuilder &max(const int a_MAX) {
            const std::string NAME = this->specification().names.front();
            return this->validate([NAME, a_MAX](const std::string &a_VALUE) {
                const int VALUE = ArgParser::parse_integer(a_VALUE, NAME);
                if (VALUE > a_MAX) {
                    throw std::runtime_error(utility::format_error_location(
                        __FILE__, __LINE__, __func__,
                        "Value for " + NAME +
                            " must be <= " + std::to_string(a_MAX) +
                            " (got: '" + a_VALUE + "')."));
                }
            });
        }

        /*********************************************************************/
        inline OptionBuilder &max(const double a_MAX) {
            const std::string NAME = this->specification().names.front();
            return this->validate([NAME, a_MAX](const std::string &a_VALUE) {
                const double VALUE = ArgParser::parse_double(a_VALUE, NAME);
                if (!std::isfinite(VALUE) || VALUE > a_MAX) {
                    throw std::runtime_error(utility::format_error_location(
                        __FILE__, __LINE__, __func__,
                        "Value for " + NAME +
                            " must be <= " + ArgParser::format_number(a_MAX) +
                            " (got: '" + a_VALUE + "')."));
                }
            });
        }

        /*********************************************************************/
        inline OptionBuilder &greater_than(const int a_MIN) {
            const std::string NAME = this->specification().names.front();
            return this->validate([NAME, a_MIN](const std::string &a_VALUE) {
                const int VALUE = ArgParser::parse_integer(a_VALUE, NAME);
                if (VALUE <= a_MIN) {
                    throw std::runtime_error(utility::format_error_location(
                        __FILE__, __LINE__, __func__,
                        "Value for " + NAME + " must be > " +
                            std::to_string(a_MIN) + " (got: '" + a_VALUE +
                            "')."));
                }
            });
        }

        /*********************************************************************/
        inline OptionBuilder &greater_than(const double a_MIN) {
            const std::string NAME = this->specification().names.front();
            return this->validate([NAME, a_MIN](const std::string &a_VALUE) {
                const double VALUE = ArgParser::parse_double(a_VALUE, NAME);
                if (!std::isfinite(VALUE) || VALUE <= a_MIN) {
                    throw std::runtime_error(utility::format_error_location(
                        __FILE__, __LINE__, __func__,
                        "Value for " + NAME + " must be > " +
                            ArgParser::format_number(a_MIN) + " (got: '" +
                            a_VALUE + "')."));
                }
            });
        }

        /*********************************************************************/
        inline OptionBuilder &less_than(const int a_MAX) {
            const std::string NAME = this->specification().names.front();
            return this->validate([NAME, a_MAX](const std::string &a_VALUE) {
                const int VALUE = ArgParser::parse_integer(a_VALUE, NAME);
                if (VALUE >= a_MAX) {
                    throw std::runtime_error(utility::format_error_location(
                        __FILE__, __LINE__, __func__,
                        "Value for " + NAME + " must be < " +
                            std::to_string(a_MAX) + " (got: '" + a_VALUE +
                            "')."));
                }
            });
        }

        /*********************************************************************/
        inline OptionBuilder &less_than(const double a_MAX) {
            const std::string NAME = this->specification().names.front();
            return this->validate([NAME, a_MAX](const std::string &a_VALUE) {
                const double VALUE = ArgParser::parse_double(a_VALUE, NAME);
                if (!std::isfinite(VALUE) || VALUE >= a_MAX) {
                    throw std::runtime_error(utility::format_error_location(
                        __FILE__, __LINE__, __func__,
                        "Value for " + NAME + " must be < " +
                            ArgParser::format_number(a_MAX) + " (got: '" +
                            a_VALUE + "')."));
                }
            });
        }

        /*********************************************************************/
        inline OptionBuilder &range(const int a_MIN, const int a_MAX) {
            return this->min(a_MIN).max(a_MAX);
        }

        /*********************************************************************/
        inline OptionBuilder &range(const double a_MIN, const double a_MAX) {
            return this->min(a_MIN).max(a_MAX);
        }

        /*********************************************************************/
        inline OptionBuilder &finite(void) {
            const std::string NAME = this->specification().names.front();
            return this->validate([NAME](const std::string &a_VALUE) {
                const double VALUE = ArgParser::parse_double(a_VALUE, NAME);
                if (!std::isfinite(VALUE)) {
                    throw std::runtime_error(utility::format_error_location(
                        __FILE__, __LINE__, __func__,
                        "Value for " + NAME + " must be finite (got: '" +
                            a_VALUE + "')."));
                }
            });
        }

        /*********************************************************************/
        inline OptionBuilder &forbid(const int a_FORBIDDEN) {
            const std::string NAME = this->specification().names.front();
            return this->validate(
                [NAME, a_FORBIDDEN](const std::string &a_VALUE) {
                    const int VALUE = ArgParser::parse_integer(a_VALUE, NAME);
                    if (VALUE == a_FORBIDDEN) {
                        throw std::runtime_error(utility::format_error_location(
                            __FILE__, __LINE__, __func__,
                            "Forbidden value for " + NAME + ": '" + a_VALUE +
                                "'."));
                    }
                });
        }

        /*********************************************************************/
        inline OptionBuilder &forbid(
            const std::initializer_list<int> a_FORBIDDEN_VALUES) {
            for (const int VALUE : a_FORBIDDEN_VALUES) {
                this->forbid(VALUE);
            }
            return *this;
        }

        /*********************************************************************/
        inline OptionBuilder &forbid(const double a_FORBIDDEN) {
            const std::string NAME = this->specification().names.front();
            return this->validate(
                [NAME, a_FORBIDDEN](const std::string &a_VALUE) {
                    const double VALUE = ArgParser::parse_double(a_VALUE, NAME);
                    if (VALUE == a_FORBIDDEN) {
                        throw std::runtime_error(utility::format_error_location(
                            __FILE__, __LINE__, __func__,
                            "Forbidden value for " + NAME + ": '" + a_VALUE +
                                "'."));
                    }
                });
        }

        /*********************************************************************/
        inline OptionBuilder &forbid(
            const std::initializer_list<double> a_FORBIDDEN_VALUES) {
            for (const double VALUE : a_FORBIDDEN_VALUES) {
                this->forbid(VALUE);
            }
            return *this;
        }

        /*********************************************************************/
        inline OptionBuilder &forbid(const std::string &a_FORBIDDEN) {
            const std::string NAME = this->specification().names.front();
            return this->validate(
                [NAME, a_FORBIDDEN](const std::string &a_VALUE) {
                    if (a_VALUE == a_FORBIDDEN) {
                        throw std::runtime_error(utility::format_error_location(
                            __FILE__, __LINE__, __func__,
                            "Forbidden value for " + NAME + ": '" + a_VALUE +
                                "'."));
                    }
                });
        }

        /*********************************************************************/
        inline OptionBuilder &forbid(
            const std::initializer_list<std::string> a_FORBIDDEN_VALUES) {
            for (const auto &value : a_FORBIDDEN_VALUES) {
                this->forbid(value);
            }
            return *this;
        }
    };

    /*************************************************************************/
    class PositionalBuilder {
       private:
        ArgParser  *m_parser_ptr;
        std::size_t m_index;

        /*********************************************************************/
        inline PositionalSpecification &specification(void) {
            return m_parser_ptr->m_positionals[m_index];
        }

       public:
        /*********************************************************************/
        PositionalBuilder(ArgParser *a_parser_ptr, const std::size_t a_INDEX)
            : m_parser_ptr(a_parser_ptr), m_index(a_INDEX) {
        }

        /*********************************************************************/
        inline PositionalBuilder &help(const std::string &a_HELP) {
            this->specification().help = a_HELP;
            return *this;
        }

        /*********************************************************************/
        inline PositionalBuilder &required(const bool a_REQUIRED = true) {
            this->specification().required = a_REQUIRED;
            return *this;
        }

        /*********************************************************************/
        inline PositionalBuilder &bind(std::string &a_target) {
            this->specification().on_value =
                [&a_target](const std::string &a_VALUE) { a_target = a_VALUE; };
            return *this;
        }

        /*********************************************************************/
        inline PositionalBuilder &bind(std::optional<std::string> &a_target) {
            this->specification().on_value =
                [&a_target](const std::string &a_VALUE) { a_target = a_VALUE; };
            return *this;
        }

        /*********************************************************************/
        inline PositionalBuilder &bind(int &a_target) {
            const std::string NAME           = this->specification().name;
            this->specification().is_numeric = true;
            this->specification().on_value =
                [&a_target, NAME](const std::string &a_VALUE) {
                    a_target = ArgParser::parse_integer(a_VALUE, NAME);
                };
            return *this;
        }

        /*********************************************************************/
        inline PositionalBuilder &bind(std::optional<int> &a_target) {
            const std::string NAME           = this->specification().name;
            this->specification().is_numeric = true;
            this->specification().on_value =
                [&a_target, NAME](const std::string &a_VALUE) {
                    a_target = ArgParser::parse_integer(a_VALUE, NAME);
                };
            return *this;
        }

        /*********************************************************************/
        inline PositionalBuilder &bind(double &a_target) {
            const std::string NAME           = this->specification().name;
            this->specification().is_numeric = true;
            this->specification().on_value =
                [&a_target, NAME](const std::string &a_VALUE) {
                    a_target = ArgParser::parse_double(a_VALUE, NAME);
                };
            return *this;
        }

        /*********************************************************************/
        inline PositionalBuilder &bind(std::optional<double> &a_target) {
            const std::string NAME           = this->specification().name;
            this->specification().is_numeric = true;
            this->specification().on_value =
                [&a_target, NAME](const std::string &a_VALUE) {
                    a_target = ArgParser::parse_double(a_VALUE, NAME);
                };
            return *this;
        }

        /*********************************************************************/
        template <class T_Value, class T_Converter>
        inline PositionalBuilder &bind(T_Value    &a_target,
                                       T_Converter a_converter) {
            this->specification().on_value =
                [&a_target, converter = std::move(a_converter)](
                    const std::string &a_VALUE) {
                    a_target = converter(a_VALUE);
                };
            return *this;
        }

        /*********************************************************************/
        inline PositionalBuilder &validate(
            std::function<void(const std::string &)> a_validator) {
            this->specification().validators.push_back(std::move(a_validator));
            return *this;
        }

        /*********************************************************************/
        inline PositionalBuilder &min(const int a_MIN) {
            const std::string NAME           = this->specification().name;
            this->specification().is_numeric = true;
            return this->validate([NAME, a_MIN](const std::string &a_VALUE) {
                const int VALUE = ArgParser::parse_integer(a_VALUE, NAME);
                if (VALUE < a_MIN) {
                    throw std::runtime_error(utility::format_error_location(
                        __FILE__, __LINE__, __func__,
                        "Value for " + NAME +
                            " must be >= " + std::to_string(a_MIN) +
                            " (got: '" + a_VALUE + "')."));
                }
            });
        }

        /*********************************************************************/
        inline PositionalBuilder &min(const double a_MIN) {
            const std::string NAME           = this->specification().name;
            this->specification().is_numeric = true;
            return this->validate([NAME, a_MIN](const std::string &a_VALUE) {
                const double VALUE = ArgParser::parse_double(a_VALUE, NAME);
                if (!std::isfinite(VALUE) || VALUE < a_MIN) {
                    throw std::runtime_error(utility::format_error_location(
                        __FILE__, __LINE__, __func__,
                        "Value for " + NAME +
                            " must be >= " + ArgParser::format_number(a_MIN) +
                            " (got: '" + a_VALUE + "')."));
                }
            });
        }

        /*********************************************************************/
        inline PositionalBuilder &max(const int a_MAX) {
            const std::string NAME           = this->specification().name;
            this->specification().is_numeric = true;
            return this->validate([NAME, a_MAX](const std::string &a_VALUE) {
                const int VALUE = ArgParser::parse_integer(a_VALUE, NAME);
                if (VALUE > a_MAX) {
                    throw std::runtime_error(utility::format_error_location(
                        __FILE__, __LINE__, __func__,
                        "Value for " + NAME +
                            " must be <= " + std::to_string(a_MAX) +
                            " (got: '" + a_VALUE + "')."));
                }
            });
        }

        /*********************************************************************/
        inline PositionalBuilder &max(const double a_MAX) {
            const std::string NAME           = this->specification().name;
            this->specification().is_numeric = true;
            return this->validate([NAME, a_MAX](const std::string &a_VALUE) {
                const double VALUE = ArgParser::parse_double(a_VALUE, NAME);
                if (!std::isfinite(VALUE) || VALUE > a_MAX) {
                    throw std::runtime_error(utility::format_error_location(
                        __FILE__, __LINE__, __func__,
                        "Value for " + NAME +
                            " must be <= " + ArgParser::format_number(a_MAX) +
                            " (got: '" + a_VALUE + "')."));
                }
            });
        }

        /*********************************************************************/
        inline PositionalBuilder &greater_than(const int a_MIN) {
            const std::string NAME           = this->specification().name;
            this->specification().is_numeric = true;
            return this->validate([NAME, a_MIN](const std::string &a_VALUE) {
                const int VALUE = ArgParser::parse_integer(a_VALUE, NAME);
                if (VALUE <= a_MIN) {
                    throw std::runtime_error(utility::format_error_location(
                        __FILE__, __LINE__, __func__,
                        "Value for " + NAME + " must be > " +
                            std::to_string(a_MIN) + " (got: '" + a_VALUE +
                            "')."));
                }
            });
        }

        /*********************************************************************/
        inline PositionalBuilder &greater_than(const double a_MIN) {
            const std::string NAME           = this->specification().name;
            this->specification().is_numeric = true;
            return this->validate([NAME, a_MIN](const std::string &a_VALUE) {
                const double VALUE = ArgParser::parse_double(a_VALUE, NAME);
                if (!std::isfinite(VALUE) || VALUE <= a_MIN) {
                    throw std::runtime_error(utility::format_error_location(
                        __FILE__, __LINE__, __func__,
                        "Value for " + NAME + " must be > " +
                            ArgParser::format_number(a_MIN) + " (got: '" +
                            a_VALUE + "')."));
                }
            });
        }

        /*********************************************************************/
        inline PositionalBuilder &less_than(const int a_MAX) {
            const std::string NAME           = this->specification().name;
            this->specification().is_numeric = true;
            return this->validate([NAME, a_MAX](const std::string &a_VALUE) {
                const int VALUE = ArgParser::parse_integer(a_VALUE, NAME);
                if (VALUE >= a_MAX) {
                    throw std::runtime_error(utility::format_error_location(
                        __FILE__, __LINE__, __func__,
                        "Value for " + NAME + " must be < " +
                            std::to_string(a_MAX) + " (got: '" + a_VALUE +
                            "')."));
                }
            });
        }

        /*********************************************************************/
        inline PositionalBuilder &less_than(const double a_MAX) {
            const std::string NAME           = this->specification().name;
            this->specification().is_numeric = true;
            return this->validate([NAME, a_MAX](const std::string &a_VALUE) {
                const double VALUE = ArgParser::parse_double(a_VALUE, NAME);
                if (!std::isfinite(VALUE) || VALUE >= a_MAX) {
                    throw std::runtime_error(utility::format_error_location(
                        __FILE__, __LINE__, __func__,
                        "Value for " + NAME + " must be < " +
                            ArgParser::format_number(a_MAX) + " (got: '" +
                            a_VALUE + "')."));
                }
            });
        }

        /*********************************************************************/
        inline PositionalBuilder &range(const int a_MIN, const int a_MAX) {
            return this->min(a_MIN).max(a_MAX);
        }

        /*********************************************************************/
        inline PositionalBuilder &range(const double a_MIN,
                                        const double a_MAX) {
            return this->min(a_MIN).max(a_MAX);
        }

        /*********************************************************************/
        inline PositionalBuilder &finite(void) {
            const std::string NAME           = this->specification().name;
            this->specification().is_numeric = true;
            return this->validate([NAME](const std::string &a_VALUE) {
                const double VALUE = ArgParser::parse_double(a_VALUE, NAME);
                if (!std::isfinite(VALUE)) {
                    throw std::runtime_error(utility::format_error_location(
                        __FILE__, __LINE__, __func__,
                        "Value for " + NAME + " must be finite (got: '" +
                            a_VALUE + "')."));
                }
            });
        }

        /*********************************************************************/
        inline PositionalBuilder &forbid(const int a_FORBIDDEN) {
            const std::string NAME           = this->specification().name;
            this->specification().is_numeric = true;
            return this->validate(
                [NAME, a_FORBIDDEN](const std::string &a_VALUE) {
                    const int VALUE = ArgParser::parse_integer(a_VALUE, NAME);
                    if (VALUE == a_FORBIDDEN) {
                        throw std::runtime_error(utility::format_error_location(
                            __FILE__, __LINE__, __func__,
                            "Forbidden value for " + NAME + ": '" + a_VALUE +
                                "'."));
                    }
                });
        }

        /*********************************************************************/
        inline PositionalBuilder &forbid(
            const std::initializer_list<int> a_FORBIDDEN_VALUES) {
            for (const int VALUE : a_FORBIDDEN_VALUES) {
                this->forbid(VALUE);
            }
            return *this;
        }

        /*********************************************************************/
        inline PositionalBuilder &forbid(const double a_FORBIDDEN) {
            const std::string NAME           = this->specification().name;
            this->specification().is_numeric = true;
            return this->validate(
                [NAME, a_FORBIDDEN](const std::string &a_VALUE) {
                    const double VALUE = ArgParser::parse_double(a_VALUE, NAME);
                    if (VALUE == a_FORBIDDEN) {
                        throw std::runtime_error(utility::format_error_location(
                            __FILE__, __LINE__, __func__,
                            "Forbidden value for " + NAME + ": '" + a_VALUE +
                                "'."));
                    }
                });
        }

        /*********************************************************************/
        inline PositionalBuilder &forbid(
            const std::initializer_list<double> a_FORBIDDEN_VALUES) {
            for (const double VALUE : a_FORBIDDEN_VALUES) {
                this->forbid(VALUE);
            }
            return *this;
        }

        /*********************************************************************/
        inline PositionalBuilder &forbid(const std::string &a_FORBIDDEN) {
            const std::string NAME = this->specification().name;
            return this->validate(
                [NAME, a_FORBIDDEN](const std::string &a_VALUE) {
                    if (a_VALUE == a_FORBIDDEN) {
                        throw std::runtime_error(utility::format_error_location(
                            __FILE__, __LINE__, __func__,
                            "Forbidden value for " + NAME + ": '" + a_VALUE +
                                "'."));
                    }
                });
        }

        /*********************************************************************/
        inline PositionalBuilder &forbid(
            const std::initializer_list<std::string> a_FORBIDDEN_VALUES) {
            for (const auto &value : a_FORBIDDEN_VALUES) {
                this->forbid(value);
            }
            return *this;
        }
    };

    /*************************************************************************/
    ArgParser(const std::string &a_PROGRAM_NAME = "",
              const std::string &a_VERSION      = "",
              const std::string &a_HEADER       = "") {
        this->initialize();
        m_program_name   = a_PROGRAM_NAME;
        m_version        = a_VERSION;
        m_header         = a_HEADER;
        m_enable_version = !m_version.empty();
    }

    /*************************************************************************/
    inline void initialize(void) {
        m_program_name.clear();
        m_resolved_program_name.clear();
        m_version.clear();
        m_header.clear();
        m_enable_help        = true;
        m_enable_version     = false;
        m_line_width         = DEFAULT_LINE_WIDTH;
        m_description_indent = DEFAULT_DESCRIPTION_INDENT;
        m_options.clear();
        m_positionals.clear();
        m_help_notes.clear();
        m_dynamic_option_handler = nullptr;
    }

    /*************************************************************************/
    inline void set_program_name(const std::string &a_PROGRAM_NAME) {
        m_program_name = a_PROGRAM_NAME;
    }

    /*************************************************************************/
    inline void set_version(const std::string &a_VERSION) {
        m_version        = a_VERSION;
        m_enable_version = !m_version.empty();
    }

    /*************************************************************************/
    inline void set_header(const std::string &a_HEADER) {
        m_header = a_HEADER;
    }

    /*************************************************************************/
    inline void enable_help_option(const bool a_ENABLE = true) noexcept {
        m_enable_help = a_ENABLE;
    }

    /*************************************************************************/
    inline void enable_version_option(const bool a_ENABLE = true) noexcept {
        m_enable_version = a_ENABLE;
    }

    /*************************************************************************/
    inline void set_line_width(const std::size_t a_LINE_WIDTH) noexcept {
        m_line_width = a_LINE_WIDTH;
    }

    /*************************************************************************/
    inline void set_description_indent(const std::size_t a_INDENT) noexcept {
        m_description_indent = a_INDENT;
    }

    /*************************************************************************/
    inline void set_dynamic_option_handler(DynamicOptionHandler a_handler) {
        m_dynamic_option_handler = std::move(a_handler);
    }

    /*************************************************************************/
    inline void add_help_note(const std::string &a_GROUP,
                              const std::string &a_LABEL,
                              const std::string &a_HELP) {
        m_help_notes.push_back(HelpNoteSpecification{a_GROUP, a_LABEL, a_HELP});
    }

    /*************************************************************************/
    inline OptionBuilder add_option(const std::string &a_NAME) {
        OptionSpecification specification;
        specification.names.push_back(a_NAME);
        specification.takes_value = true;
        m_options.push_back(std::move(specification));
        return OptionBuilder(this, m_options.size() - 1);
    }

    /*************************************************************************/
    inline OptionBuilder add_option(
        const std::initializer_list<std::string> a_NAMES) {
        if (a_NAMES.size() == 0) {
            throw std::logic_error(utility::format_error_location(
                __FILE__, __LINE__, __func__,
                "Option must have at least one name."));
        }
        OptionSpecification specification;
        specification.names.assign(a_NAMES.begin(), a_NAMES.end());
        specification.takes_value = true;
        m_options.push_back(std::move(specification));
        return OptionBuilder(this, m_options.size() - 1);
    }

    /*************************************************************************/
    inline OptionBuilder add_flag(const std::string &a_NAME) {
        OptionSpecification specification;
        specification.names.push_back(a_NAME);
        specification.takes_value = false;
        m_options.push_back(std::move(specification));
        return OptionBuilder(this, m_options.size() - 1);
    }

    /*************************************************************************/
    inline OptionBuilder add_flag(
        const std::initializer_list<std::string> a_NAMES) {
        if (a_NAMES.size() == 0) {
            throw std::logic_error(utility::format_error_location(
                __FILE__, __LINE__, __func__,
                "Flag must have at least one name."));
        }
        OptionSpecification specification;
        specification.names.assign(a_NAMES.begin(), a_NAMES.end());
        specification.takes_value = false;
        m_options.push_back(std::move(specification));
        return OptionBuilder(this, m_options.size() - 1);
    }

    /*************************************************************************/
    inline PositionalBuilder add_positional(const std::string &a_NAME) {
        PositionalSpecification specification;
        specification.name = a_NAME;
        m_positionals.push_back(std::move(specification));
        return PositionalBuilder(this, m_positionals.size() - 1);
    }

    /*************************************************************************/
    inline std::string program_name(void) const {
        if (!m_program_name.empty()) {
            return m_program_name;
        }
        if (!m_resolved_program_name.empty()) {
            return m_resolved_program_name;
        }
        return "program";
    }

    /*************************************************************************/
    inline std::string format_version(void) const {
        if (!m_header.empty()) {
            return m_header;
        }
        if (!m_version.empty()) {
            return this->program_name() + " " + m_version;
        }
        return this->program_name();
    }

    /*************************************************************************/
    inline void print_version(std::ostream &a_output_stream = std::cout) const {
        a_output_stream << this->format_version() << std::endl;
    }

    /*************************************************************************/
    inline std::string format_usage(void) const {
        std::ostringstream output_stream;

        if (!m_header.empty()) {
            output_stream << "\n";
            for (const auto &line : wrap_text(m_header, m_line_width)) {
                output_stream << line << "\n";
            }
        }

        const std::string USAGE_PREFIX_PLAIN = "Usage: " + this->program_name();
        std::vector<std::string> usage_tokens;
        if (!m_options.empty() || m_enable_help || m_enable_version) {
            usage_tokens.emplace_back("[OPTIONS]");
        }
        for (const auto &positional : m_positionals) {
            if (positional.required) {
                usage_tokens.push_back(positional.name);
            } else {
                usage_tokens.push_back("[" + positional.name + "]");
            }
        }

        output_stream << "\n"
                      << utility::bold("Usage:") << " " << this->program_name();
        std::size_t       column = USAGE_PREFIX_PLAIN.size();
        const std::string USAGE_CONTINUATION_INDENT(
            std::min<std::size_t>(USAGE_PREFIX_PLAIN.size() + 1, 16), ' ');
        for (const auto &token : usage_tokens) {
            if (column + 1 + token.size() > m_line_width &&
                column > USAGE_PREFIX_PLAIN.size()) {
                output_stream << "\n" << USAGE_CONTINUATION_INDENT << token;
                column = USAGE_CONTINUATION_INDENT.size() + token.size();
            } else {
                output_stream << " " << token;
                column += 1 + token.size();
            }
        }
        output_stream << "\n";

        /**
         * Positional arguments section.
         */
        if (!m_positionals.empty()) {
            output_stream << "\n" << utility::bold("Arguments:") << "\n";
            for (const auto &positional : m_positionals) {
                output_stream
                    << this->format_entry(positional.name, positional.help);
            }
        }

        /**
         * Collect option groups in order of first appearance.
         */
        bool                     has_custom_group = false;
        std::vector<std::string> group_order;
        auto register_group = [&](const std::string &a_GROUP_NAME) {
            if (std::find(group_order.begin(), group_order.end(),
                          a_GROUP_NAME) == group_order.end()) {
                group_order.push_back(a_GROUP_NAME);
            }
        };

        for (const auto &option : m_options) {
            if (!option.group.empty()) {
                has_custom_group = true;
            }
        }
        for (const auto &note : m_help_notes) {
            if (!note.group.empty()) {
                has_custom_group = true;
            }
        }

        for (const auto &option : m_options) {
            register_group(option.group.empty() ? "Options" : option.group);
        }
        for (const auto &note : m_help_notes) {
            register_group(note.group.empty() ? "Options" : note.group);
        }

        const std::string GENERAL_GROUP =
            has_custom_group ? "General" : "Options";
        if (m_enable_help || m_enable_version) {
            register_group(GENERAL_GROUP);
        }

        for (const auto &group_name : group_order) {
            output_stream << "\n" << utility::bold(group_name + ":") << "\n";
            for (const auto &option : m_options) {
                const std::string OPTION_GROUP =
                    option.group.empty() ? "Options" : option.group;
                if (OPTION_GROUP != group_name) {
                    continue;
                }
                std::string description = option.help;
                if (!option.default_label.empty()) {
                    if (!description.empty()) {
                        description += " ";
                    }
                    description += "(default: " + option.default_label + ")";
                }
                output_stream << this->format_entry(format_option_label(option),
                                                    description);
            }
            for (const auto &note : m_help_notes) {
                const std::string NOTE_GROUP =
                    note.group.empty() ? "Options" : note.group;
                if (NOTE_GROUP != group_name) {
                    continue;
                }
                output_stream << this->format_entry(note.label, note.help);
            }
            if (group_name == GENERAL_GROUP) {
                if (m_enable_help) {
                    output_stream << this->format_entry(
                        "-h, --help", "Show this help message and exit.");
                }
                if (m_enable_version) {
                    output_stream << this->format_entry(
                        "--version", "Show version information and exit.");
                }
            }
        }

        return output_stream.str();
    }

    /*************************************************************************/
    inline void print_usage(std::ostream &a_output_stream = std::cout) const {
        a_output_stream << this->format_usage();
    }

    /*************************************************************************/
    inline ParseStatus parse(const int argc, const char *argv[]) {
        std::vector<std::string> arguments;
        arguments.reserve(argc > 0 ? static_cast<std::size_t>(argc) : 0);
        for (int i = 0; i < argc; i++) {
            if (argv[i] != nullptr) {
                arguments.emplace_back(argv[i]);
            }
        }
        return this->parse(arguments);
    }

    /*************************************************************************/
    inline ParseStatus parse(const std::vector<std::string> &a_ARGUMENTS) {
        for (auto &option : m_options) {
            option.is_specified = false;
        }
        for (auto &positional : m_positionals) {
            positional.is_specified = false;
        }

        if (!a_ARGUMENTS.empty()) {
            m_resolved_program_name = extract_program_name(a_ARGUMENTS[0]);
        }

        std::size_t positional_cursor = 0;
        bool        positional_only   = false;

        std::size_t i = 1;
        while (i < a_ARGUMENTS.size()) {
            const std::string &TOKEN = a_ARGUMENTS[i];

            if (!positional_only && TOKEN == "--") {
                positional_only = true;
                i++;
                continue;
            }

            if (!positional_only && m_enable_help &&
                (TOKEN == "-h" || TOKEN == "--help")) {
                return ParseStatus::HelpRequested;
            }

            if (!positional_only && m_enable_version && TOKEN == "--version") {
                return ParseStatus::VersionRequested;
            }

            if (!positional_only && TOKEN.size() > 1 && TOKEN[0] == '-') {
                std::string                option_name = TOKEN;
                std::optional<std::string> inline_value;

                if (TOKEN.rfind("--", 0) == 0) {
                    const auto EQUAL_POSITION = TOKEN.find('=');
                    if (EQUAL_POSITION != std::string::npos) {
                        option_name  = TOKEN.substr(0, EQUAL_POSITION);
                        inline_value = TOKEN.substr(EQUAL_POSITION + 1);
                    }
                }

                const auto OPTION_INDEX = this->find_option_index(option_name);
                if (!OPTION_INDEX.has_value()) {
                    if (m_dynamic_option_handler) {
                        bool consumed_next = false;
                        auto consume_next  = [&](void) -> std::string {
                            if (i + 1 >= a_ARGUMENTS.size()) {
                                throw std::runtime_error(
                                    utility::format_error_location(
                                        __FILE__, __LINE__, __func__,
                                        "Option '" + option_name +
                                            "' requires a value."));
                            }
                            consumed_next = true;
                            return a_ARGUMENTS[i + 1];
                        };
                        if (m_dynamic_option_handler(option_name, inline_value,
                                                     consume_next)) {
                            i += consumed_next ? 2 : 1;
                            continue;
                        }
                    }
                    if (!(positional_cursor < m_positionals.size() &&
                          m_positionals[positional_cursor].is_numeric &&
                          is_negative_number_token(TOKEN))) {
                        throw std::runtime_error(utility::format_error_location(
                            __FILE__, __LINE__, __func__,
                            "Unknown option: '" + option_name + "'."));
                    }
                }

                if (OPTION_INDEX.has_value()) {
                    auto &option        = m_options[*OPTION_INDEX];
                    option.is_specified = true;

                    if (option.takes_value) {
                        std::string value;
                        if (inline_value.has_value()) {
                            value = *inline_value;
                            i++;
                        } else {
                            if (i + 1 >= a_ARGUMENTS.size()) {
                                throw std::runtime_error(
                                    utility::format_error_location(
                                        __FILE__, __LINE__, __func__,
                                        "Option '" + option_name +
                                            "' requires a value."));
                            }
                            value = a_ARGUMENTS[i + 1];
                            i += 2;
                        }
                        for (const auto &validator : option.validators) {
                            validator(value);
                        }
                        if (option.on_value) {
                            option.on_value(value);
                        }
                    } else {
                        if (inline_value.has_value()) {
                            throw std::runtime_error(
                                utility::format_error_location(
                                    __FILE__, __LINE__, __func__,
                                    "Flag '" + option_name +
                                        "' does not accept a value."));
                        }
                        if (option.on_flag) {
                            option.on_flag();
                        }
                        i++;
                    }
                    continue;
                }
            }

            if (positional_cursor >= m_positionals.size()) {
                throw std::runtime_error(utility::format_error_location(
                    __FILE__, __LINE__, __func__,
                    "Unexpected positional argument: '" + TOKEN + "'."));
            }

            auto &positional        = m_positionals[positional_cursor];
            positional.is_specified = true;
            for (const auto &validator : positional.validators) {
                validator(TOKEN);
            }
            if (positional.on_value) {
                positional.on_value(TOKEN);
            }
            positional_cursor++;
            i++;
        }

        /**
         * Validate mutually exclusive options.
         */
        for (const auto &option : m_options) {
            if (!option.is_specified) {
                continue;
            }
            for (const auto &excluded_name : option.excludes) {
                const auto EXCLUDED_INDEX =
                    this->find_option_index(excluded_name);
                if (EXCLUDED_INDEX.has_value() &&
                    m_options[*EXCLUDED_INDEX].is_specified) {
                    throw std::runtime_error(utility::format_error_location(
                        __FILE__, __LINE__, __func__,
                        "The options " + option.names.front() + " and " +
                            m_options[*EXCLUDED_INDEX].names.front() +
                            " cannot be used simultaneously."));
                }
            }
        }

        /**
         * Validate required positional arguments.
         */
        for (const auto &positional : m_positionals) {
            if (positional.required && !positional.is_specified) {
                throw std::runtime_error(utility::format_error_location(
                    __FILE__, __LINE__, __func__,
                    "Missing required positional argument: '" +
                        positional.name + "'."));
            }
        }

        return ParseStatus::Success;
    }
};
}  // namespace printemps::utility
#endif
/*****************************************************************************/
// END
/*****************************************************************************/
