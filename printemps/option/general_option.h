/*****************************************************************************/
// Copyright (c) 2020-2026 Yuji KOGUMA
// Released under the MIT license
// https://opensource.org/licenses/mit-license.php
/*****************************************************************************/
#ifndef PRINTEMPS_OPTION_GENERAL_OPTION_H__
#define PRINTEMPS_OPTION_GENERAL_OPTION_H__

namespace printemps::option {
/*****************************************************************************/
struct GeneralOption {
    static constexpr double DEFAULT_TIME_MAX               = 120.0;
    static constexpr double DEFAULT_TARGET_OBJECTIVE_VALUE = -1E100;
    static constexpr int    DEFAULT_SEED                   = 1;

    inline static const std::vector<algorithm_type::AlgorithmType>
        DEFAULT_ALGORITHM_SEQUENCE = {
            algorithm_type::AlgorithmType::PDLP,          //
            algorithm_type::AlgorithmType::LagrangeDual,  //
            algorithm_type::AlgorithmType::CDCL,          //
            algorithm_type::AlgorithmType::LocalSearch,   //
            algorithm_type::AlgorithmType::TabuSearch     //
    };

    utility::ConstrainedValue<double> time_max =
        utility::ConstrainedValue<double>::Builder(DEFAULT_TIME_MAX)
            .prefix("general")
            .name("time_max")
            .build();

    utility::ConstrainedValue<double> target_objective_value =
        utility::ConstrainedValue<double>::Builder(
            DEFAULT_TARGET_OBJECTIVE_VALUE)
            .prefix("general")
            .name("target_objective_value")
            .build();

    utility::ConstrainedValue<int> seed =
        utility::ConstrainedValue<int>::Builder(DEFAULT_SEED)
            .prefix("general")
            .name("seed")
            .build();

    std::vector<algorithm_type::AlgorithmType> algorithm_sequence;

    /*************************************************************************/
    GeneralOption(void) {
        this->initialize();
    }

    /*************************************************************************/
    GeneralOption(const utility::json::JSONObject& a_OBJECT) {
        this->setup(a_OBJECT);
    }

    /*************************************************************************/
    inline void initialize(void) {
        this->time_max.reset();
        this->target_objective_value.reset();
        this->seed.reset();
        this->algorithm_sequence = DEFAULT_ALGORITHM_SEQUENCE;
    }

    /*************************************************************************/
    inline void print(void) const {
        utility::print_with_label(  //
            " -- ",
            this->time_max.full_name() + ": " +  //
                utility::to_string(              //
                    this->time_max.value(), "%f"),
            true);

        utility::print_with_label(  //
            " -- ",
            this->target_objective_value.full_name() + ": " +  //
                utility::to_string(                            //
                    this->target_objective_value.value(), "%.3e"),
            true);

        utility::print_with_label(  //
            " -- ",
            this->seed.full_name() + ": " +  //
                utility::to_string(          //
                    this->seed.value(), "%d"),
            true);

        std::string sequence_string = "[";
        for (std::size_t i = 0; i < this->algorithm_sequence.size(); i++) {
            if (i > 0) {
                sequence_string += ", ";
            }
            sequence_string += algorithm_type::AlgorithmTypeInverseMap.at(
                this->algorithm_sequence[i]);
        }
        sequence_string += "]";

        utility::print_with_label(  //
            " -- ",
            "general.algorithm_sequence: " +  //
                sequence_string,
            true);
    }

    /**************************************************************************/
    inline void setup(const utility::json::JSONObject& a_OBJECT) {
        this->initialize();

        read_json(&this->time_max, a_OBJECT);
        read_json(&this->target_objective_value, a_OBJECT);
        read_json(&this->seed, a_OBJECT);

        read_json(                      //
            &this->algorithm_sequence,  //
            "algorithm_sequence", a_OBJECT);
    }

    /**************************************************************************/
    inline utility::json::JSONObject to_json(void) const {
        utility::json::JSONObject object;
        object.emplace_back(        //
            this->time_max.name(),  //
            this->time_max.value());

        object.emplace_back(                      //
            this->target_objective_value.name(),  //
            this->target_objective_value.value());

        object.emplace_back(    //
            this->seed.name(),  //
            this->seed.value());

        utility::json::JSONArray sequence_array;
        for (const auto& algorithm : this->algorithm_sequence) {
            sequence_array.emplace_back(
                algorithm_type::AlgorithmTypeInverseMap.at(algorithm));
        }
        object.emplace_back(       //
            "algorithm_sequence",  //
            sequence_array);

        return object;
    }
};
}  // namespace printemps::option

#endif
/*****************************************************************************/
// END
/*****************************************************************************/
