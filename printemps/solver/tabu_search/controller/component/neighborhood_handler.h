/*****************************************************************************/
// Copyright (c) 2020-2026 Yuji KOGUMA
// Released under the MIT license
// https://opensource.org/licenses/mit-license.php
/*****************************************************************************/
#ifndef PRINTEMPS_SOLVER_TABU_SEARCH_CONTROLLER_COMPONENT_NEIGHBORHOOD_HANDLER_H__
#define PRINTEMPS_SOLVER_TABU_SEARCH_CONTROLLER_COMPONENT_NEIGHBORHOOD_HANDLER_H__

namespace printemps::solver::tabu_search::controller::component {
/*****************************************************************************/
struct NeighborhoodState {
    bool is_enabled_special_neighborhood_move;

    /*************************************************************************/
    NeighborhoodState(void) {
        this->initialize();
    }

    /*************************************************************************/
    inline void initialize(void) {
        this->is_enabled_special_neighborhood_move = false;
    }
};

/*****************************************************************************/
template <class T_Variable, class T_Expression>
class NeighborhoodHandler {
   private:
    model::Model<T_Variable, T_Expression>* m_model_ptr;
    option::Option                          m_option;

   public:
    /*************************************************************************/
    NeighborhoodHandler(void) {
        this->initialize();
    }

    /*************************************************************************/
    inline void initialize(void) {
        m_model_ptr = nullptr;
        m_option.initialize();
    }

    /*************************************************************************/
    inline void setup(model::Model<T_Variable, T_Expression>* a_model_ptr,
                      const option::Option&                   a_OPTION,
                      NeighborhoodState*                      a_state_ptr) {
        this->initialize();
        m_model_ptr = a_model_ptr;
        m_option    = a_OPTION;
        a_state_ptr->initialize();
    }

    /*************************************************************************/
    inline void update(const Observation& a_OBSERVATION,
                       std::mt19937*      a_mt19937_ptr,
                       NeighborhoodState* a_state_ptr) {
        a_state_ptr->is_enabled_special_neighborhood_move = false;

        PROFILE("update_special_neighborhood_moves") {
            if (a_OBSERVATION.is_global_augmented_incumbent_updated) {
                this->disable_special_neighborhood_moves(a_state_ptr);
            } else {
                if (a_OBSERVATION.tabu_search_result.number_of_iterations ==
                    m_option.tabu_search.inner_iteration_max) {
                    this->enable_special_neighborhood_moves(a_state_ptr);
                }
            }
        }

        PROFILE("update_chain_moves") {
            if (a_OBSERVATION.is_global_augmented_incumbent_updated) {
                if (m_option.neighborhood.is_enabled_chain_move) {
                    this->clear_chain_moves();
                }
            }

            if (m_model_ptr->neighborhood().chain().is_enabled() &&
                m_option.neighborhood.chain_move_capacity > 0) {
                this->sort_and_deduplicate_chain_moves();
            }

            if (static_cast<int>(
                    m_model_ptr->neighborhood().chain().moves().size()) >
                m_option.neighborhood.chain_move_capacity) {
                this->reduce_chain_moves(a_mt19937_ptr);
            }
        }
    }

    /*************************************************************************/
    inline void disable_special_neighborhood_moves(
        NeighborhoodState* a_state_ptr) {
        m_model_ptr->neighborhood().disable_special_neighborhood_moves();
        a_state_ptr->is_enabled_special_neighborhood_move = false;
    }

    /*************************************************************************/
    inline void enable_special_neighborhood_moves(
        NeighborhoodState* a_state_ptr) {
        m_model_ptr->neighborhood().enable_special_neighborhood_moves();
        a_state_ptr->is_enabled_special_neighborhood_move = true;
    }

    /*************************************************************************/
    inline void clear_chain_moves(void) {
        m_model_ptr->neighborhood().chain().clear_moves();
    }

    /*************************************************************************/
    inline void sort_and_deduplicate_chain_moves(void) {
        if (!m_model_ptr->neighborhood().chain().is_modified()) {
            return;
        }
        m_model_ptr->neighborhood().chain().sort_moves();
        m_model_ptr->neighborhood().chain().deduplicate_moves();
        m_model_ptr->neighborhood().chain().reset_is_modified();
        m_model_ptr->neighborhood().chain().reindex_cached_moves();
    }

    /*************************************************************************/
    inline void reduce_chain_moves(std::mt19937* a_mt19937_ptr) {
        switch (m_option.neighborhood.chain_move_reduce_mode) {
            case option::chain_move_reduce_mode::OverlapRate: {
                m_model_ptr->neighborhood().chain().reduce_moves(
                    m_option.neighborhood.chain_move_capacity);
                break;
            }
            case option::chain_move_reduce_mode::Shuffle: {
                m_model_ptr->neighborhood().chain().shuffle_moves(
                    a_mt19937_ptr);
                m_model_ptr->neighborhood().chain().reduce_moves(
                    m_option.neighborhood.chain_move_capacity);
                break;
            }
            default: {
                throw std::logic_error(utility::format_error_location(
                    __FILE__, __LINE__, __func__,
                    "The specified chain move reduce mode is invalid."));
            }
        }
        m_model_ptr->neighborhood().chain().reindex_cached_moves();
    }
};
}  // namespace printemps::solver::tabu_search::controller::component
#endif
/*****************************************************************************/
// END
/*****************************************************************************/
