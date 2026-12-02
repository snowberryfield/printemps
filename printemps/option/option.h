/*****************************************************************************/
// Copyright (c) 2020-2026 Yuji KOGUMA
// Released under the MIT license
// https://opensource.org/licenses/mit-license.php
/*****************************************************************************/
#ifndef PRINTEMPS_OPTION_OPTION_H__
#define PRINTEMPS_OPTION_OPTION_H__

#include "enumerate/enumerate.h"
#include "read_json.h"

#include "general_option.h"
#include "penalty_option.h"
#include "parallel_option.h"
#include "preprocess_option.h"
#include "restart_option.h"
#include "neighborhood_option.h"
#include "output_option.h"
#include "pdlp_option.h"
#include "lagrange_dual_option.h"
#include "local_search_option.h"
#include "tabu_search_option.h"
#include "evaluation_cache_option.h"
#include "cdcl_option.h"

namespace printemps::option {
/*****************************************************************************/
struct Option {
    GeneralOption         general;
    PenaltyOption         penalty;
    ParallelOption        parallel;
    PreprocessOption      preprocess;
    RestartOption         restart;
    NeighborhoodOption    neighborhood;
    OutputOption          output;
    PDLPOption            pdlp;
    CDCLOption            cdcl;
    LagrangeDualOption    lagrange_dual;
    LocalSearchOption     local_search;
    TabuSearchOption      tabu_search;
    EvaluationCacheOption evaluation_cache;

    /*************************************************************************/
    Option(void) {
        this->initialize();
    }

    /*************************************************************************/
    Option(const std::string &a_FILE_NAME) {
        this->setup(a_FILE_NAME);
    }

    /*************************************************************************/
    void initialize(void) {
        this->general.initialize();
        this->penalty.initialize();
        this->parallel.initialize();
        this->preprocess.initialize();
        this->restart.initialize();
        this->neighborhood.initialize();
        this->output.initialize();
        this->cdcl.initialize();
        this->pdlp.initialize();
        this->lagrange_dual.initialize();
        this->local_search.initialize();
        this->tabu_search.initialize();
        this->evaluation_cache.initialize();
    }

    /*************************************************************************/
    void print(void) const {
        utility::print_single_line(true);
        utility::print_info("The values for options are specified as follows:",
                            true);

        this->general.print();
        this->penalty.print();
        this->parallel.print();
        this->preprocess.print();
        this->restart.print();
        this->neighborhood.print();
        this->output.print();
        this->cdcl.print();
        this->pdlp.print();
        this->lagrange_dual.print();
        this->local_search.print();
        this->tabu_search.print();
        this->evaluation_cache.print();
    }

   public:
    /**************************************************************************/
    inline void setup(const std::string &a_FILE_NAME) {
        this->setup(utility::json::read_json_object(a_FILE_NAME));
    }

    /**************************************************************************/
    inline void setup(const utility::json::JsonObject &a_OPTION_OBJECT) {
        Option option;

        if (a_OPTION_OBJECT.find("general")) {
            option.general =
                GeneralOption(std::any_cast<utility::json::JsonObject>(
                    a_OPTION_OBJECT.at("general")));
        }

        if (a_OPTION_OBJECT.find("penalty")) {
            option.penalty =
                PenaltyOption(std::any_cast<utility::json::JsonObject>(
                    a_OPTION_OBJECT.at("penalty")));
        }

        if (a_OPTION_OBJECT.find("parallel")) {
            option.parallel =
                ParallelOption(std::any_cast<utility::json::JsonObject>(
                    a_OPTION_OBJECT.at("parallel")));
        }

        if (a_OPTION_OBJECT.find("preprocess")) {
            option.preprocess =
                PreprocessOption(std::any_cast<utility::json::JsonObject>(
                    a_OPTION_OBJECT.at("preprocess")));
        }

        if (a_OPTION_OBJECT.find("restart")) {
            option.restart =
                RestartOption(std::any_cast<utility::json::JsonObject>(
                    a_OPTION_OBJECT.at("restart")));
        }

        if (a_OPTION_OBJECT.find("neighborhood")) {
            option.neighborhood =
                NeighborhoodOption(std::any_cast<utility::json::JsonObject>(
                    a_OPTION_OBJECT.at("neighborhood")));
        }

        if (a_OPTION_OBJECT.find("output")) {
            option.output =
                OutputOption(std::any_cast<utility::json::JsonObject>(
                    a_OPTION_OBJECT.at("output")));
        }

        if (a_OPTION_OBJECT.find("cdcl")) {
            option.cdcl = CDCLOption(std::any_cast<utility::json::JsonObject>(
                a_OPTION_OBJECT.at("cdcl")));
        }

        if (a_OPTION_OBJECT.find("pdlp")) {
            option.pdlp = PDLPOption(std::any_cast<utility::json::JsonObject>(
                a_OPTION_OBJECT.at("pdlp")));
        }

        if (a_OPTION_OBJECT.find("lagrange_dual")) {
            option.lagrange_dual =
                LagrangeDualOption(std::any_cast<utility::json::JsonObject>(
                    a_OPTION_OBJECT.at("lagrange_dual")));
        }

        if (a_OPTION_OBJECT.find("local_search")) {
            option.local_search =
                LocalSearchOption(std::any_cast<utility::json::JsonObject>(
                    a_OPTION_OBJECT.at("local_search")));
        }

        if (a_OPTION_OBJECT.find("tabu_search")) {
            option.tabu_search =
                TabuSearchOption(std::any_cast<utility::json::JsonObject>(
                    a_OPTION_OBJECT.at("tabu_search")));
        }

        if (a_OPTION_OBJECT.find("evaluation_cache")) {
            option.evaluation_cache =
                EvaluationCacheOption(std::any_cast<utility::json::JsonObject>(
                    a_OPTION_OBJECT.at("evaluation_cache")));
        }

        *this = option;
    }

    /**************************************************************************/
    inline utility::json::JsonObject to_json(void) const {
        utility::json::JsonObject object;
        object.emplace_back("general", this->general.to_json());
        object.emplace_back("penalty", this->penalty.to_json());
        object.emplace_back("parallel", this->parallel.to_json());
        object.emplace_back("preprocess", this->preprocess.to_json());
        object.emplace_back("restart", this->restart.to_json());
        object.emplace_back("neighborhood", this->neighborhood.to_json());
        object.emplace_back("output", this->output.to_json());
        object.emplace_back("cdcl", this->cdcl.to_json());
        object.emplace_back("pdlp", this->pdlp.to_json());
        object.emplace_back("lagrange_dual", this->lagrange_dual.to_json());
        object.emplace_back("local_search", this->local_search.to_json());
        object.emplace_back("tabu_search", this->tabu_search.to_json());
        object.emplace_back("evaluation_cache",
                            this->evaluation_cache.to_json());

        return object;
    };
};
}  // namespace printemps::option

#endif
/*****************************************************************************/
// END
/*****************************************************************************/