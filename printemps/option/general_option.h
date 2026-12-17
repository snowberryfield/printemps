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
    double                                     time_max;
    double                                     target_objective_value;
    int                                        seed;
    std::vector<algorithm_type::AlgorithmType> algorithm_sequence;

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

    /*************************************************************************/
    GeneralOption(void) {
        this->initialize();
    }

    /*************************************************************************/
    GeneralOption(const utility::json::JSONObject &a_OBJECT) {
        this->setup(a_OBJECT);
    }

    /*************************************************************************/
    void initialize(void) {
        this->time_max               = DEFAULT_TIME_MAX;
        this->target_objective_value = DEFAULT_TARGET_OBJECTIVE_VALUE;
        this->seed                   = DEFAULT_SEED;
        this->algorithm_sequence     = DEFAULT_ALGORITHM_SEQUENCE;
    }

    /*************************************************************************/
    void print(void) const {
        utility::print_with_label(  //
            " -- ",
            "general.time_max: " +   //
                utility::to_string(  //
                    this->time_max, "%f"),
            true);

        utility::print_with_label(  //
            " -- ",
            "general.target_objective_value: " +  //
                utility::to_string(               //
                    this->target_objective_value, "%.3e"),
            true);

        utility::print_with_label(  //
            " -- ",
            "general.seed: " +       //
                utility::to_string(  //
                    this->seed, "%d"),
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
    inline void setup(const utility::json::JSONObject &a_OBJECT) {
        this->initialize();

        read_json(            //
            &this->time_max,  //
            "time_max", a_OBJECT);

        read_json(                          //
            &this->target_objective_value,  //
            "target_objective_value", a_OBJECT);

        read_json(        //
            &this->seed,  //
            "seed", a_OBJECT);

        read_json(                      //
            &this->algorithm_sequence,  //
            "algorithm_sequence", a_OBJECT);
    }

    /**************************************************************************/
    inline utility::json::JSONObject to_json(void) const {
        utility::json::JSONObject object;
        object.emplace_back(  //
            "time_max",       //
            this->time_max);

        object.emplace_back(           //
            "target_objective_value",  //
            this->target_objective_value);

        object.emplace_back(  //
            "seed",           //
            this->seed);

        utility::json::JSONArray sequence_array;
        for (const auto &algorithm : this->algorithm_sequence) {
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
