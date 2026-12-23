/*****************************************************************************/
// Copyright (c) 2020-2026 Yuji KOGUMA
// Released under the MIT license
// https://opensource.org/licenses/mit-license.php
/*****************************************************************************/
#ifndef PRINTEMPS_OPTION_PREPROCESS_OPTION_H__
#define PRINTEMPS_OPTION_PREPROCESS_OPTION_H__

namespace printemps::option {
/*****************************************************************************/
struct PreprocessOption {
    bool is_enabled_presolve;
    bool is_enabled_remove_duplicated_constraints;
    bool is_enabled_remove_implicit_fixed_variables;
    bool is_enabled_remove_redundant_set_variables;
    bool is_enabled_remove_redundant_set_constraints;
    bool is_enabled_extract_implicit_equality_constraints;
    bool is_enabled_online_bounding;
    bool is_enabled_initial_value_correction;
    bool is_enabled_partial_feasible_enumeration;
    bool is_enabled_extract_dependent_exclusive_or;
    bool is_enabled_extract_dependent_exclusive_nor;
    bool is_enabled_extract_dependent_inverted_integers;
    bool is_enabled_extract_dependent_balanced_integers;
    bool is_enabled_extract_dependent_constant_sum_integers;
    bool is_enabled_extract_dependent_constant_difference_integers;
    bool is_enabled_extract_dependent_constant_ratio_integers;
    bool is_enabled_extract_dependent_trinomial_exclusive_nor;
    bool is_enabled_extract_dependent_all_or_nothing;
    bool is_enabled_extract_dependent_intermediate;
    bool is_enabled_extract_dependent_using_partial_feasible_enumeration;

    static constexpr bool  //
        DEFAULT_IS_ENABLED_PRESOLVE = true;
    static constexpr bool  //
        DEFAULT_IS_ENABLED_REMOVE_DUPLICATED_CONSTRAINTS = true;
    static constexpr bool  //
        DEFAULT_IS_ENABLED_REMOVE_IMPLICIT_FIXED_VARIABLES = true;
    static constexpr bool  //
        DEFAULT_IS_ENABLED_REMOVE_REDUNDANT_SET_VARIABLES = true;
    static constexpr bool  //
        DEFAULT_IS_ENABLED_REMOVE_REDUNDANT_SET_CONSTRAINTS = true;
    static constexpr bool  //
        DEFAULT_IS_ENABLED_EXTRACT_IMPLICIT_EQUALITY_CONSTRAINTS = true;
    static constexpr bool  //
        DEFAULT_IS_ENABLED_ONLINE_BOUNDING = true;
    static constexpr bool  //
        DEFAULT_IS_ENABLED_INITIAL_VALUE_CORRECTION = true;
    static constexpr bool  //
        DEFAULT_IS_ENABLED_PARTIAL_FEASIBLE_ENUMERATION = true;
    static constexpr bool  //
        DEFAULT_IS_ENABLED_EXTRACT_DEPENDENT_EXCLUSIVE_OR = true;
    static constexpr bool  //
        DEFAULT_IS_ENABLED_EXTRACT_DEPENDENT_EXCLUSIVE_NOR = true;
    static constexpr bool  //
        DEFAULT_IS_ENABLED_EXTRACT_DEPENDENT_INVERTED_INTEGERS = true;
    static constexpr bool  //
        DEFAULT_IS_ENABLED_EXTRACT_DEPENDENT_BALANCED_INTEGERS = true;
    static constexpr bool  //
        DEFAULT_IS_ENABLED_EXTRACT_DEPENDENT_CONSTANT_SUM_INTEGERS = true;
    static constexpr bool  //
        DEFAULT_IS_ENABLED_EXTRACT_DEPENDENT_CONSTANT_DIFFERENCE_INTEGERS =
            true;
    static constexpr bool  //
        DEFAULT_IS_ENABLED_EXTRACT_DEPENDENT_CONSTANT_RATIO_INTEGERS = true;
    static constexpr bool  //
        DEFAULT_IS_ENABLED_EXTRACT_DEPENDENT_TRINOMIAL_EXCLUSIVE_NOR = true;
    static constexpr bool  //
        DEFAULT_IS_ENABLED_EXTRACT_DEPENDENT_ALL_OR_NOTHING = true;
    static constexpr bool  //
        DEFAULT_IS_ENABLED_EXTRACT_DEPENDENT_INTERMEDIATE = true;
    static constexpr bool  //
        DEFAULT_IS_ENABLED_EXTRACT_DEPENDENT_USING_PARTIAL_FEASIBLE_ENUMERATION =
            true;

    /*************************************************************************/
    PreprocessOption(void) {
        this->initialize();
    }

    /*************************************************************************/
    PreprocessOption(const utility::json::JSONObject& a_OBJECT) {
        this->setup(a_OBJECT);
    }

    /*************************************************************************/
    inline void initialize(void) {
        this->is_enabled_presolve = DEFAULT_IS_ENABLED_PRESOLVE;

        this->is_enabled_remove_duplicated_constraints =

            DEFAULT_IS_ENABLED_REMOVE_DUPLICATED_CONSTRAINTS;

        this->is_enabled_remove_implicit_fixed_variables =

            DEFAULT_IS_ENABLED_REMOVE_IMPLICIT_FIXED_VARIABLES;

        this->is_enabled_remove_redundant_set_variables =

            DEFAULT_IS_ENABLED_REMOVE_REDUNDANT_SET_VARIABLES;

        this->is_enabled_remove_redundant_set_constraints =

            DEFAULT_IS_ENABLED_REMOVE_REDUNDANT_SET_CONSTRAINTS;

        this->is_enabled_extract_implicit_equality_constraints =

            DEFAULT_IS_ENABLED_EXTRACT_IMPLICIT_EQUALITY_CONSTRAINTS;

        this->is_enabled_online_bounding = DEFAULT_IS_ENABLED_ONLINE_BOUNDING;

        this->is_enabled_initial_value_correction =
            DEFAULT_IS_ENABLED_INITIAL_VALUE_CORRECTION;

        this->is_enabled_partial_feasible_enumeration =

            DEFAULT_IS_ENABLED_PARTIAL_FEASIBLE_ENUMERATION;

        this->is_enabled_extract_dependent_exclusive_or =

            DEFAULT_IS_ENABLED_EXTRACT_DEPENDENT_EXCLUSIVE_OR;

        this->is_enabled_extract_dependent_exclusive_nor =

            DEFAULT_IS_ENABLED_EXTRACT_DEPENDENT_EXCLUSIVE_NOR;

        this->is_enabled_extract_dependent_inverted_integers =

            DEFAULT_IS_ENABLED_EXTRACT_DEPENDENT_INVERTED_INTEGERS;

        this->is_enabled_extract_dependent_balanced_integers =

            DEFAULT_IS_ENABLED_EXTRACT_DEPENDENT_BALANCED_INTEGERS;

        this->is_enabled_extract_dependent_constant_sum_integers =

            DEFAULT_IS_ENABLED_EXTRACT_DEPENDENT_CONSTANT_SUM_INTEGERS;

        this->is_enabled_extract_dependent_constant_difference_integers =

            DEFAULT_IS_ENABLED_EXTRACT_DEPENDENT_CONSTANT_DIFFERENCE_INTEGERS;

        this->is_enabled_extract_dependent_constant_ratio_integers =

            DEFAULT_IS_ENABLED_EXTRACT_DEPENDENT_CONSTANT_RATIO_INTEGERS;

        this->is_enabled_extract_dependent_trinomial_exclusive_nor =

            DEFAULT_IS_ENABLED_EXTRACT_DEPENDENT_TRINOMIAL_EXCLUSIVE_NOR;

        this->is_enabled_extract_dependent_all_or_nothing =

            DEFAULT_IS_ENABLED_EXTRACT_DEPENDENT_ALL_OR_NOTHING;

        this->is_enabled_extract_dependent_intermediate =

            DEFAULT_IS_ENABLED_EXTRACT_DEPENDENT_INTERMEDIATE;

        this->is_enabled_extract_dependent_using_partial_feasible_enumeration =

            DEFAULT_IS_ENABLED_EXTRACT_DEPENDENT_USING_PARTIAL_FEASIBLE_ENUMERATION;
    }

    /*************************************************************************/
    inline void print(void) const {
        utility::print_with_label(  //
            " -- ",
            "preprocess.is_enabled_presolve: " +  //
                utility::to_true_or_false(        //
                    this->is_enabled_presolve),
            true);

        utility::print_with_label(  //
            " -- ",
            "preprocess.is_enabled_remove_duplicated_constraints: " +  //
                utility::to_true_or_false(                             //
                    this->is_enabled_remove_duplicated_constraints),
            true);

        utility::print_with_label(  //
            " -- ",
            "preprocess.is_enabled_remove_implicit_fixed_variables: " +  //
                utility::to_true_or_false(                               //
                    this->is_enabled_remove_implicit_fixed_variables),
            true);

        utility::print_with_label(  //
            " -- ",
            "preprocess.is_enabled_remove_redundant_set_variables: " +  //
                utility::to_true_or_false(                              //
                    this->is_enabled_remove_redundant_set_variables),
            true);

        utility::print_with_label(  //
            " -- ",
            "preprocess.is_enabled_remove_redundant_set_constraints: " +  //
                utility::to_true_or_false(                                //
                    this->is_enabled_remove_redundant_set_constraints),
            true);

        utility::print_with_label(
            " -- ",
            ""
            "preprocess.is_enabled_extract_implicit_equality_constraints:"
            " " +                           //
                utility::to_true_or_false(  //
                    this->is_enabled_extract_implicit_equality_constraints),
            true);

        utility::print_with_label(  //
            " -- ",
            "preprocess.is_enabled_online_bounding: " +  //
                utility::to_true_or_false(               //
                    this->is_enabled_online_bounding),
            true);

        utility::print_with_label(  //
            " -- ",
            "preprocess.is_enabled_initial_value_correction: " +  //
                utility::to_true_or_false(                        //
                    this->is_enabled_initial_value_correction),
            true);

        utility::print_with_label(  //
            " -- ",
            "preprocess.is_enabled_partial_feasible_enumeration: " +  //
                utility::to_true_or_false(                            //
                    this->is_enabled_partial_feasible_enumeration),
            true);

        utility::print_with_label(  //
            " -- ",
            "preprocess.is_enabled_extract_dependent_exclusive_or: " +  //
                utility::to_true_or_false(                              //
                    this->is_enabled_extract_dependent_exclusive_or),
            true);

        utility::print_with_label(  //
            " -- ",
            "preprocess.is_enabled_extract_dependent_exclusive_nor: " +  //
                utility::to_true_or_false(                               //
                    this->is_enabled_extract_dependent_exclusive_nor),
            true);

        utility::print_with_label(  //
            " -- ",
            "preprocess.is_enabled_extract_dependent_inverted_integers: " +  //
                utility::to_true_or_false(                                   //
                    this->is_enabled_extract_dependent_inverted_integers),
            true);

        utility::print_with_label(  //
            " -- ",
            "preprocess.is_enabled_extract_dependent_balanced_integers: " +  //
                utility::to_true_or_false(                                   //
                    this->is_enabled_extract_dependent_balanced_integers),
            true);

        utility::print_with_label(  //
            " -- ",
            ""
            "preprocess.is_enabled_extract_dependent_constant_sum_integers: "
            " " +                           //
                utility::to_true_or_false(  //
                    this->is_enabled_extract_dependent_constant_sum_integers),
            true);

        utility::print_with_label(  //
            " -- ",
            ""
            "preprocess.is_enabled_extract_dependent_constant_difference_"
            "integers: " +                  //
                utility::to_true_or_false(  //
                    this->is_enabled_extract_dependent_constant_difference_integers),
            true);

        utility::print_with_label(  //
            " -- ",
            ""
            "preprocess.is_enabled_extract_dependent_constant_ratio_integers:"
            " " +                           //
                utility::to_true_or_false(  //
                    this->is_enabled_extract_dependent_constant_ratio_integers),
            true);

        utility::print_with_label(  //
            " -- ",
            ""
            "preprocess.is_enabled_extract_dependent_trinomial_exclusive_nor:"
            " " +                           //
                utility::to_true_or_false(  //
                    this->is_enabled_extract_dependent_trinomial_exclusive_nor),
            true);

        utility::print_with_label(  //
            " -- ",
            ""
            "preprocess.is_enabled_extract_dependent_all_or_nothing:"
            " " +                           //
                utility::to_true_or_false(  //
                    this->is_enabled_extract_dependent_all_or_nothing),
            true);

        utility::print_with_label(  //
            " -- ",
            "preprocess.is_enabled_extract_dependent_intermediate: " +  //
                utility::to_true_or_false(                              //
                    this->is_enabled_extract_dependent_intermediate),
            true);

        utility::print_with_label(  //
            " -- ",
            ""
            "preprocess.is_enabled_extract_dependent_using_partial_feasible_"
            "enumeration: " +               //
                utility::to_true_or_false(  //
                    this->is_enabled_extract_dependent_using_partial_feasible_enumeration),
            true);
    }

    /**************************************************************************/
    inline void setup(const utility::json::JSONObject& a_OBJECT) {
        this->initialize();

        read_json(                       //
            &this->is_enabled_presolve,  //
            "is_enabled_presolve", a_OBJECT);

        read_json(                                            //
            &this->is_enabled_remove_duplicated_constraints,  //
            "is_enabled_remove_duplicated_constraints", a_OBJECT);

        read_json(                                              //
            &this->is_enabled_remove_implicit_fixed_variables,  //
            "is_enabled_remove_implicit_fixed_variables", a_OBJECT);

        read_json(                                             //
            &this->is_enabled_remove_redundant_set_variables,  //
            "is_enabled_remove_redundant_set_variables", a_OBJECT);

        read_json(                                               //
            &this->is_enabled_remove_redundant_set_constraints,  //
            "is_enabled_remove_redundant_set_constraints", a_OBJECT);

        read_json(                                                    //
            &this->is_enabled_extract_implicit_equality_constraints,  //
            "is_enabled_extract_implicit_equality_constraints", a_OBJECT);

        read_json(                              //
            &this->is_enabled_online_bounding,  //
            "is_enabled_online_bounding", a_OBJECT);

        read_json(                                       //
            &this->is_enabled_initial_value_correction,  //
            "is_enabled_initial_value_correction", a_OBJECT);

        read_json(                                           //
            &this->is_enabled_partial_feasible_enumeration,  //
            "is_enabled_partial_feasible_enumeration", a_OBJECT);

        read_json(                                             //
            &this->is_enabled_extract_dependent_exclusive_or,  //
            "is_enabled_extract_dependent_exclusive_or", a_OBJECT);

        read_json(                                              //
            &this->is_enabled_extract_dependent_exclusive_nor,  //
            "is_enabled_extract_dependent_exclusive_nor", a_OBJECT);

        read_json(                                                  //
            &this->is_enabled_extract_dependent_inverted_integers,  //
            "is_enabled_extract_dependent_inverted_integers", a_OBJECT);

        read_json(                                                  //
            &this->is_enabled_extract_dependent_balanced_integers,  //
            "is_enabled_extract_dependent_balanced_integers", a_OBJECT);

        read_json(                                                      //
            &this->is_enabled_extract_dependent_constant_sum_integers,  //
            "is_enabled_extract_dependent_constant_sum_integers", a_OBJECT);

        read_json(  //
            &this->is_enabled_extract_dependent_constant_difference_integers,  //
            "is_enabled_extract_dependent_constant_difference_integers",
            a_OBJECT);

        read_json(                                                        //
            &this->is_enabled_extract_dependent_constant_ratio_integers,  //
            "is_enabled_extract_dependent_constant_ratio_integers", a_OBJECT);

        read_json(                                                        //
            &this->is_enabled_extract_dependent_trinomial_exclusive_nor,  //
            "is_enabled_extract_dependent_trinomial_exclusive_nor", a_OBJECT);

        read_json(                                               //
            &this->is_enabled_extract_dependent_all_or_nothing,  //
            "is_enabled_extract_dependent_all_or_nothing", a_OBJECT);

        read_json(                                             //
            &this->is_enabled_extract_dependent_intermediate,  //
            "is_enabled_extract_dependent_intermediate", a_OBJECT);

        read_json(  //
            &this->is_enabled_extract_dependent_using_partial_feasible_enumeration,  //
            "is_enabled_extract_dependent_using_partial_feasible_enumeration",
            a_OBJECT);
    }

    /**************************************************************************/
    inline utility::json::JSONObject to_json(void) const {
        utility::json::JSONObject object;
        object.emplace_back(        //
            "is_enabled_presolve",  //
            this->is_enabled_presolve);

        object.emplace_back(                             //
            "is_enabled_remove_duplicated_constraints",  //
            this->is_enabled_remove_duplicated_constraints);

        object.emplace_back(                               //
            "is_enabled_remove_implicit_fixed_variables",  //
            this->is_enabled_remove_implicit_fixed_variables);

        object.emplace_back(                              //
            "is_enabled_remove_redundant_set_variables",  //
            this->is_enabled_remove_redundant_set_variables);

        object.emplace_back(                                //
            "is_enabled_remove_redundant_set_constraints",  //
            this->is_enabled_remove_redundant_set_constraints);

        object.emplace_back(                                     //
            "is_enabled_extract_implicit_equality_constraints",  //
            this->is_enabled_extract_implicit_equality_constraints);

        object.emplace_back(               //
            "is_enabled_online_bounding",  //
            this->is_enabled_online_bounding);

        object.emplace_back(                        //
            "is_enabled_initial_value_correction",  //
            this->is_enabled_initial_value_correction);

        object.emplace_back(                            //
            "is_enabled_partial_feasible_enumeration",  //
            this->is_enabled_partial_feasible_enumeration);

        object.emplace_back(                              //
            "is_enabled_extract_dependent_exclusive_or",  //
            this->is_enabled_extract_dependent_exclusive_or);

        object.emplace_back(                               //
            "is_enabled_extract_dependent_exclusive_nor",  //
            this->is_enabled_extract_dependent_exclusive_nor);

        object.emplace_back(                                   //
            "is_enabled_extract_dependent_inverted_integers",  //
            this->is_enabled_extract_dependent_inverted_integers);

        object.emplace_back(                                   //
            "is_enabled_extract_dependent_balanced_integers",  //
            this->is_enabled_extract_dependent_balanced_integers);

        object.emplace_back(                                       //
            "is_enabled_extract_dependent_constant_sum_integers",  //
            this->is_enabled_extract_dependent_constant_sum_integers);

        object.emplace_back(                                              //
            "is_enabled_extract_dependent_constant_difference_integers",  //
            this->is_enabled_extract_dependent_constant_difference_integers);

        object.emplace_back(                                         //
            "is_enabled_extract_dependent_constant_ratio_integers",  //
            this->is_enabled_extract_dependent_constant_ratio_integers);

        object.emplace_back(                                         //
            "is_enabled_extract_dependent_trinomial_exclusive_nor",  //
            this->is_enabled_extract_dependent_trinomial_exclusive_nor);

        object.emplace_back(                                //
            "is_enabled_extract_dependent_all_or_nothing",  //
            this->is_enabled_extract_dependent_all_or_nothing);

        object.emplace_back(                              //
            "is_enabled_extract_dependent_intermediate",  //
            this->is_enabled_extract_dependent_intermediate);

        object.emplace_back(  //
            "is_enabled_extract_dependent_using_partial_feasible_enumeration",  //
            this->is_enabled_extract_dependent_using_partial_feasible_enumeration);

        return object;
    }

    /**************************************************************************/
    inline bool is_enabled_extract_dependent(void) const {
        std::vector<bool> flags = {
            this->is_enabled_extract_dependent_exclusive_or,
            this->is_enabled_extract_dependent_exclusive_nor,
            this->is_enabled_extract_dependent_inverted_integers,
            this->is_enabled_extract_dependent_balanced_integers,
            this->is_enabled_extract_dependent_constant_sum_integers,
            this->is_enabled_extract_dependent_constant_difference_integers,
            this->is_enabled_extract_dependent_constant_ratio_integers,
            this->is_enabled_extract_dependent_trinomial_exclusive_nor,
            this->is_enabled_extract_dependent_all_or_nothing,
            this->is_enabled_extract_dependent_intermediate,
            this->is_enabled_extract_dependent_using_partial_feasible_enumeration,
        };

        for (auto flag : flags) {
            if (flag) {
                return true;
            }
        }

        return false;
    }
};
}  // namespace printemps::option

#endif
/*****************************************************************************/
// END
/*****************************************************************************/
