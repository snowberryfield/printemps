/*****************************************************************************/
// Copyright (c) 2020-2026 Yuji KOGUMA
// Released under the MIT license
// https://opensource.org/licenses/mit-license.php
/*****************************************************************************/
#ifndef PRINTEMPS_MODEL_MODEL_H__
#define PRINTEMPS_MODEL_MODEL_H__

namespace printemps::solver {
template <class T_Variable, class T_Expression>
struct Result;

template <class T_Variable, class T_Expression>
class Solver;
}  // namespace printemps::solver

namespace printemps::model {

/*****************************************************************************/
template <class T_Variable, class T_Expression>
class Model {
    friend class model_handler::Builder<T_Variable, T_Expression>;
    friend class model_handler::ComponentCreator<T_Variable, T_Expression>;
    friend class model_handler::Evaluator<T_Variable, T_Expression>;
    friend class model_handler::Updater<T_Variable, T_Expression>;

   private:
    std::string m_name;

    std::vector<model_component::VariableProxy<T_Variable, T_Expression>>
        m_variable_proxies;
    std::vector<model_component::ExpressionProxy<T_Variable, T_Expression>>
        m_expression_proxies;
    std::vector<model_component::Expression<T_Variable, T_Expression> *>
        m_enabled_expression_ptrs;
    std::vector<model_component::ConstraintProxy<T_Variable, T_Expression>>
        m_constraint_proxies;

    model_component::Objective<T_Variable, T_Expression> m_objective;

    std::vector<model_component::ConstraintCompact<T_Variable, T_Expression>>
        m_constraint_compacts;

    std::vector<std::string> m_variable_names;
    std::vector<std::string> m_expression_names;
    std::vector<std::string> m_constraint_names;

    bool m_is_defined_objective;
    bool m_is_minimization;
    bool m_is_solved;
    bool m_is_all_integer_coefficients;
    bool m_is_all_integer_objective_coefficients;
    bool m_is_all_binary_variables;
    bool m_is_all_binary_or_pure_slack_variables;
    bool m_is_all_one_constraint_coefficients;
    bool m_is_monotone;

    bool m_current_is_feasible;
    bool m_previous_is_feasible;

    int m_number_of_violative_constraints;

    std::vector<int> m_violative_constraint_positions;

    double m_global_penalty_coefficient;
    double m_sign;

    std::vector<model_component::Selection<T_Variable, T_Expression>>
        m_selections;

    std::vector<model_component::Constraint<T_Variable, T_Expression> *>
        m_current_violative_constraint_ptrs;

    std::vector<model_component::Variable<T_Variable, T_Expression> *>
        m_objective_improvable_variable_ptrs;
    std::vector<model_component::Variable<T_Variable, T_Expression> *>
        m_feasibility_improvable_variable_ptrs;

    std::vector<
        std::pair<model_component::Variable<T_Variable, T_Expression> *,
                  model_component::Variable<T_Variable, T_Expression> *>>
        m_flippable_variable_ptr_pairs;

    neighborhood::Neighborhood<T_Variable, T_Expression> m_neighborhood;

    preprocess::ProblemSizeReducer<T_Variable, T_Expression>
        m_problem_size_reducer;
    preprocess::PartialFeasibleEnumerator<T_Variable, T_Expression>
        m_partial_feasible_enumerator;
    preprocess::DependentIntegerVariableExtractor<T_Variable, T_Expression>
        m_dependent_integer_variable_extractor;
    preprocess::DependentBinaryVariableExtractor<T_Variable, T_Expression>
        m_dependent_binary_variable_extractor;
    preprocess::DependentVariableEliminator<T_Variable, T_Expression>
        m_dependent_variable_eliminator;
    preprocess::PureSlackVariableExtractor<T_Variable, T_Expression>
        m_pure_slack_variable_extractor;

    std::vector<model_component::PureSlackVariable<T_Variable, T_Expression>>
        m_pure_slack_variables;

    preprocess::Verifier<T_Variable, T_Expression> m_verifier;

    model_handler::Reference<T_Variable, T_Expression> m_reference_original;
    model_handler::Reference<T_Variable, T_Expression> m_reference;
    model_handler::Builder<T_Variable, T_Expression>   m_builder;
    model_handler::ComponentCreator<T_Variable, T_Expression>
                                                        m_component_creator;
    model_handler::Evaluator<T_Variable, T_Expression>  m_evaluator;
    model_handler::Updater<T_Variable, T_Expression>    m_updater;
    model_handler::Printer<T_Variable, T_Expression>    m_printer;
    model_handler::MIPHandler<T_Variable, T_Expression> m_mip_handler;
    model_handler::ModelOPBHandler<T_Variable, T_Expression>  m_opb_handler;
    model_handler::ModelWCNFHandler<T_Variable, T_Expression> m_wcnf_handler;
    model_handler::ModelJSONHandler<T_Variable, T_Expression> m_json_handler;
    model_handler::MatrixModelHandler<T_Variable, T_Expression>
        m_matrix_model_handler;
    model_handler::InitialSolutionHandler<T_Variable, T_Expression>
        m_initial_solution_handler;
    model_handler::StateExporter<T_Variable, T_Expression> m_state_exporter;
    model_handler::Inspector<T_Variable, T_Expression>     m_inspector;

    /*************************************************************************/
    Model(const Model &) = default;

    /*************************************************************************/
    Model &operator=(const Model &) = default;

   public:
    /*************************************************************************/
    Model(void) {
        this->initialize();
    }

    /*************************************************************************/
    Model(const std::string &a_NAME) {
        this->initialize();
        this->set_name(a_NAME);
    }

    /*************************************************************************/
    void initialize(void) {
        m_name = "";

        m_variable_proxies.reserve(model_handler::ComponentCreatorConstant::
                                       MAX_NUMBER_OF_VARIABLE_PROXIES);
        m_expression_proxies.reserve(model_handler::ComponentCreatorConstant::
                                         MAX_NUMBER_OF_EXPRESSION_PROXIES);
        m_constraint_proxies.reserve(model_handler::ComponentCreatorConstant::
                                         MAX_NUMBER_OF_CONSTRAINT_PROXIES);
        m_objective.initialize();
        m_constraint_compacts.clear();

        m_variable_names.clear();
        m_expression_names.clear();
        m_constraint_names.clear();

        m_is_defined_objective                  = false;
        m_is_minimization                       = true;
        m_is_solved                             = false;
        m_is_all_integer_coefficients           = false;
        m_is_all_integer_objective_coefficients = false;
        m_is_all_binary_variables               = false;
        m_is_all_binary_or_pure_slack_variables = false;
        m_is_all_one_constraint_coefficients    = false;
        m_is_monotone                           = false;

        m_current_is_feasible  = false;
        m_previous_is_feasible = false;

        m_number_of_violative_constraints = 0;
        m_violative_constraint_positions.clear();

        m_global_penalty_coefficient = 0.0;
        m_sign                       = 1.0;

        m_selections.clear();
        m_pure_slack_variables.clear();
        m_current_violative_constraint_ptrs.clear();
        m_objective_improvable_variable_ptrs.clear();
        m_feasibility_improvable_variable_ptrs.clear();
        m_flippable_variable_ptr_pairs.clear();

        m_neighborhood.initialize();
        m_problem_size_reducer.setup(this);
        m_partial_feasible_enumerator.setup(this);
        m_dependent_integer_variable_extractor.setup(this);
        m_dependent_binary_variable_extractor.setup(this);
        m_dependent_variable_eliminator.setup(this);
        m_pure_slack_variable_extractor.setup(this);

        m_verifier.setup(this);

        m_reference_original.setup(this);
        m_reference.setup(this);
        m_builder.setup(this);
        m_component_creator.setup(this);
        m_evaluator.setup(this);
        m_updater.setup(this);
        m_printer.setup(this);
        m_mip_handler.setup(this);
        m_opb_handler.setup(this);
        m_wcnf_handler.setup(this);
        m_json_handler.setup(this);
        m_matrix_model_handler.setup(this);
        m_initial_solution_handler.setup(this);
        m_state_exporter.setup(this);
        m_inspector.setup(this);
    }

    /*************************************************************************/
    inline void build(const option::Option &a_OPTION,
                      const bool            a_IS_ENABLED_PRINT) {
        m_builder.build(a_OPTION, a_IS_ENABLED_PRINT);
    }

    /*************************************************************************/
    inline solver::Result<T_Variable, T_Expression> solve(void);

    /*************************************************************************/
    inline solver::Result<T_Variable, T_Expression> solve(
        const option::Option &a_OPTION);

    /*************************************************************************/
    inline solver::Solver<T_Variable, T_Expression> solver(void);

    /*************************************************************************/
    inline solver::Solver<T_Variable, T_Expression> solver(
        const option::Option &a_OPTION);

    /*************************************************************************/
    inline void read_mps(const std::string &a_FILE_NAME,
                         const bool         a_ACCEPT_CONTINUOUS = false) {
        mip::MIP mip;
        mip.read_mps(a_FILE_NAME);
        this->initialize();
        m_mip_handler.import(mip, a_ACCEPT_CONTINUOUS);
        this->set_name(utility::base_name(a_FILE_NAME));
    }

    /*************************************************************************/
    inline void read_lp(const std::string &a_FILE_NAME,
                        const bool         a_ACCEPT_CONTINUOUS = false) {
        mip::MIP mip;
        mip.read_lp(a_FILE_NAME);
        this->initialize();
        m_mip_handler.import(mip, a_ACCEPT_CONTINUOUS);
        this->set_name(utility::base_name(a_FILE_NAME));
    }

    /*************************************************************************/
    inline void read_opb(const std::string &a_FILE_NAME) {
        opb::OPB opb;
        opb.read_opb(a_FILE_NAME);
        this->initialize();
        m_opb_handler.import(opb);
        this->set_name(utility::base_name(a_FILE_NAME));
    }

    /*************************************************************************/
    inline void read_wcnf(const std::string &a_FILE_NAME) {
        wcnf::WCNF wcnf;
        wcnf.read_wcnf(a_FILE_NAME);
        this->initialize();
        m_wcnf_handler.import(wcnf);
        this->set_name(utility::base_name(a_FILE_NAME));
    }

    /*************************************************************************/
    inline void read_file(const std::string &a_FILE_NAME,
                          const bool         a_ACCEPT_CONTINUOUS = false) {
        const std::string EXTENSION =
            utility::to_lowercase(utility::extract_extension(a_FILE_NAME));
        if (EXTENSION == "mps") {
            this->read_mps(a_FILE_NAME, a_ACCEPT_CONTINUOUS);
        } else if (EXTENSION == "lp") {
            this->read_lp(a_FILE_NAME, a_ACCEPT_CONTINUOUS);
        } else if (EXTENSION == "opb" || EXTENSION == "wbo" ||
                   EXTENSION == "pb") {
            this->read_opb(a_FILE_NAME);
        } else if (EXTENSION == "wcnf") {
            this->read_wcnf(a_FILE_NAME);
        } else {
            throw std::runtime_error(utility::format_error_location(
                __FILE__, __LINE__, __func__,
                "The specified instance file format is not supported: " +
                    EXTENSION));
        }
    }

    /*************************************************************************/
    inline void set_name(const std::string &a_NAME) {
        m_name = a_NAME;
    }

    /*************************************************************************/
    inline const std::string &name(void) const {
        return m_name;
    }

    /*************************************************************************/
    inline model_component::VariableProxy<T_Variable, T_Expression> &
    create_variable(const std::string &a_NAME) {
        return m_component_creator.create_variable(a_NAME);
    }

    /*************************************************************************/
    inline model_component::VariableProxy<T_Variable, T_Expression> &
    create_variable(const std::string &a_NAME,         //
                    const T_Variable   a_LOWER_BOUND,  //
                    const T_Variable   a_UPPER_BOUND) {
        return m_component_creator.create_variable(  //
            a_NAME, a_LOWER_BOUND, a_UPPER_BOUND);
    }

    /*************************************************************************/
    inline model_component::VariableProxy<T_Variable, T_Expression> &
    create_variables(const std::string &a_NAME,  //
                     const int          a_NUMBER_OF_ELEMENTS) {
        return m_component_creator.create_variables(  //
            a_NAME, a_NUMBER_OF_ELEMENTS);
    }

    /*************************************************************************/
    inline model_component::VariableProxy<T_Variable, T_Expression> &
    create_variables(const std::string &a_NAME,                //
                     const int          a_NUMBER_OF_ELEMENTS,  //
                     const T_Variable   a_LOWER_BOUND,         //
                     const T_Variable   a_UPPER_BOUND) {
        return m_component_creator.create_variables(  //
            a_NAME, a_NUMBER_OF_ELEMENTS, a_LOWER_BOUND, a_UPPER_BOUND);
    }

    /*************************************************************************/
    inline model_component::VariableProxy<T_Variable, T_Expression> &
    create_variables(const std::string      &a_NAME,  //
                     const std::vector<int> &a_SHAPE) {
        return m_component_creator.create_variables(  //
            a_NAME, a_SHAPE);
    }

    /*************************************************************************/
    inline model_component::VariableProxy<T_Variable, T_Expression> &
    create_variables(const std::string      &a_NAME,         //
                     const std::vector<int> &a_SHAPE,        //
                     const T_Variable        a_LOWER_BOUND,  //
                     const T_Variable        a_UPPER_BOUND) {
        return m_component_creator.create_variables(  //
            a_NAME, a_SHAPE, a_LOWER_BOUND, a_UPPER_BOUND);
    }

    /*************************************************************************/
    inline model_component::ExpressionProxy<T_Variable, T_Expression> &
    create_expression(const std::string &a_NAME) {
        return m_component_creator.create_expression(a_NAME);
    }

    /*************************************************************************/
    inline model_component::ExpressionProxy<T_Variable, T_Expression> &
    create_expressions(const std::string &a_NAME,  //
                       int                a_NUMBER_OF_ELEMENTS) {
        return m_component_creator.create_expressions(  //
            a_NAME, a_NUMBER_OF_ELEMENTS);
    }

    /*************************************************************************/
    inline model_component::ExpressionProxy<T_Variable, T_Expression> &
    create_expressions(const std::string      &a_NAME,  //
                       const std::vector<int> &a_SHAPE) {
        return m_component_creator.create_expressions(  //
            a_NAME, a_SHAPE);
    }

    /*************************************************************************/
    template <template <class, class> class T_ExpressionLike>
    inline model_component::ExpressionProxy<T_Variable, T_Expression> &
    create_expression(
        const std::string                                &a_NAME,  //
        const T_ExpressionLike<T_Variable, T_Expression> &a_EXPRESSION_LIKE) {
        return m_component_creator.create_expression(  //
            a_NAME, a_EXPRESSION_LIKE);
    }

    /*************************************************************************/
    inline model_component::ExpressionProxy<T_Variable, T_Expression> &
    create_expression(
        const std::string &a_NAME,  //
        const model_component::Expression<T_Variable, T_Expression>
            &a_EXPRESSION) {
        return m_component_creator.create_expression(  //
            a_NAME, a_EXPRESSION);
    }

    /*************************************************************************/
    inline model_component::ConstraintProxy<T_Variable, T_Expression> &
    create_constraint(const std::string &a_NAME) {
        return m_component_creator.create_constraint(a_NAME);
    }

    /*************************************************************************/
    inline model_component::ConstraintProxy<T_Variable, T_Expression> &
    create_constraints(const std::string &a_NAME,  //
                       int                a_NUMBER_OF_ELEMENTS) {
        return m_component_creator.create_constraints(  //
            a_NAME, a_NUMBER_OF_ELEMENTS);
    }

    /*************************************************************************/
    inline model_component::ConstraintProxy<T_Variable, T_Expression> &
    create_constraints(const std::string      &a_NAME,  //
                       const std::vector<int> &a_SHAPE) {
        return m_component_creator.create_constraints(  //
            a_NAME, a_SHAPE);
    }

    /*************************************************************************/
    inline model_component::ConstraintProxy<T_Variable, T_Expression> &
    create_constraint(
        const std::string &a_NAME,  //
        const model_component::Constraint<T_Variable, T_Expression>
            &a_CONSTRAINT) {
        return m_component_creator.create_constraint(  //
            a_NAME, a_CONSTRAINT);
    }

    /*************************************************************************/
    template <template <class, class> class T_ExpressionLike>
    inline void minimize(
        const T_ExpressionLike<T_Variable, T_Expression> &a_EXPRESSION_LIKE) {
        m_component_creator.minimize(a_EXPRESSION_LIKE);
    }

    /*************************************************************************/
    inline void minimize(
        const model_component::Expression<T_Variable, T_Expression>
            &a_EXPRESSION) {
        m_component_creator.minimize(a_EXPRESSION);
    }

    /*************************************************************************/
    template <template <class, class> class T_ExpressionLike>
    inline void maximize(
        const T_ExpressionLike<T_Variable, T_Expression> &a_EXPRESSION_LIKE) {
        m_component_creator.maximize(a_EXPRESSION_LIKE);
    }

    /*************************************************************************/
    inline void maximize(
        const model_component::Expression<T_Variable, T_Expression>
            &a_EXPRESSION) {
        m_component_creator.maximize(a_EXPRESSION);
    }

    /*************************************************************************/
    inline std::vector<
        model_component::VariableProxy<T_Variable, T_Expression>> &
    variable_proxies(void) noexcept {
        return m_variable_proxies;
    }

    /*************************************************************************/
    inline const std::vector<
        model_component::VariableProxy<T_Variable, T_Expression>> &
    variable_proxies(void) const noexcept {
        return m_variable_proxies;
    }

    /*************************************************************************/
    inline std::vector<
        model_component::ExpressionProxy<T_Variable, T_Expression>> &
    expression_proxies(void) noexcept {
        return m_expression_proxies;
    }

    /*************************************************************************/
    inline const std::vector<
        model_component::ExpressionProxy<T_Variable, T_Expression>> &
    expression_proxies(void) const noexcept {
        return m_expression_proxies;
    }

    /*************************************************************************/
    inline const std::vector<
        model_component::Expression<T_Variable, T_Expression> *> &
    enabled_expression_ptrs(void) const noexcept {
        return m_enabled_expression_ptrs;
    }

    /*************************************************************************/
    inline std::vector<
        model_component::ConstraintProxy<T_Variable, T_Expression>> &
    constraint_proxies(void) {
        return m_constraint_proxies;
    }

    /*************************************************************************/
    inline const std::vector<
        model_component::ConstraintProxy<T_Variable, T_Expression>> &
    constraint_proxies(void) const noexcept {
        return m_constraint_proxies;
    }

    /*************************************************************************/
    inline model_component::Objective<T_Variable, T_Expression> &objective(
        void) noexcept {
        return m_objective;
    }

    /*************************************************************************/
    inline const model_component::Objective<T_Variable, T_Expression> &
    objective(void) const noexcept {
        return m_objective;
    }

    /*************************************************************************/
    inline const std::vector<
        model_component::ConstraintCompact<T_Variable, T_Expression>> &
    constraint_compacts(void) const noexcept {
        return m_constraint_compacts;
    }

    /*************************************************************************/
    inline std::vector<
        model_component::ConstraintCompact<T_Variable, T_Expression>> &
    constraint_compacts(void) noexcept {
        return m_constraint_compacts;
    }

    /*************************************************************************/
    inline const std::vector<std::string> &variable_names(void) const noexcept {
        return m_variable_names;
    }

    /*************************************************************************/
    inline const std::vector<std::string> &expression_names(
        void) const noexcept {
        return m_expression_names;
    }

    /*************************************************************************/
    inline const std::vector<std::string> &constraint_names(
        void) const noexcept {
        return m_constraint_names;
    }

    /*************************************************************************/
    inline bool is_defined_objective(void) const noexcept {
        return m_is_defined_objective;
    }

    /*************************************************************************/
    inline void set_is_minimization(const bool a_IS_MINIMIZATION) noexcept {
        m_is_minimization = a_IS_MINIMIZATION;
        m_sign            = a_IS_MINIMIZATION ? 1.0 : -1.0;
    }

    /*************************************************************************/
    inline bool is_minimization(void) const noexcept {
        return m_is_minimization;
    }

    /*************************************************************************/
    inline void set_is_solved(const bool a_IS_SOLVED) noexcept {
        m_is_solved = a_IS_SOLVED;
    }

    /*************************************************************************/
    inline bool is_solved(void) const noexcept {
        return m_is_solved;
    }

    /*************************************************************************/
    inline bool is_all_integer_coefficients(void) const noexcept {
        return m_is_all_integer_coefficients;
    }

    /*************************************************************************/
    inline bool is_all_integer_objective_coefficients(void) const noexcept {
        return m_is_all_integer_objective_coefficients;
    }

    /*************************************************************************/
    inline bool is_all_binary_variables(void) const noexcept {
        return m_is_all_binary_variables;
    }

    /*************************************************************************/
    inline bool is_all_binary_or_pure_slack_variables(void) const noexcept {
        return m_is_all_binary_or_pure_slack_variables;
    }

    /*************************************************************************/
    inline bool is_all_one_constraint_coefficients(void) const noexcept {
        return m_is_all_one_constraint_coefficients;
    }

    /*************************************************************************/
    inline bool is_monotone(void) const noexcept {
        return m_is_monotone;
    }

    /*************************************************************************/
    inline bool is_feasible(void) const noexcept {
        return m_current_is_feasible;
    }

    /*************************************************************************/
    inline bool current_is_feasible(void) const noexcept {
        return m_current_is_feasible;
    }

    /*************************************************************************/
    inline bool previous_is_feasible(void) const noexcept {
        return m_previous_is_feasible;
    }

    /*************************************************************************/
    inline void set_global_penalty_coefficient(
        const double a_GLOBAL_PENALTY_COEFFICIENT) noexcept {
        m_global_penalty_coefficient = a_GLOBAL_PENALTY_COEFFICIENT;
    }

    /*************************************************************************/
    inline double global_penalty_coefficient(void) const noexcept {
        return m_global_penalty_coefficient;
    }

    /*************************************************************************/
    inline double sign(void) const noexcept {
        /**
         * In this program, maximization problems are solved as minimization
         * problems by negating the objective function values. This method
         * is used to show objective function values for output.
         */
        return m_sign;
    }

    /*************************************************************************/
    inline const std::vector<
        model_component::Selection<T_Variable, T_Expression>> &
    selections(void) const noexcept {
        return m_selections;
    }

    /*************************************************************************/
    inline std::vector<
        model_component::PureSlackVariable<T_Variable, T_Expression>> &
    pure_slack_variables(void) noexcept {
        return m_pure_slack_variables;
    }

    /*************************************************************************/
    inline const std::vector<
        model_component::PureSlackVariable<T_Variable, T_Expression>> &
    pure_slack_variables(void) const noexcept {
        return m_pure_slack_variables;
    }

    /*************************************************************************/
    inline preprocess::PureSlackVariableExtractor<T_Variable, T_Expression> &
    pure_slack_variable_extractor(void) noexcept {
        return m_pure_slack_variable_extractor;
    }

    /*************************************************************************/
    inline const std::vector<
        model_component::Constraint<T_Variable, T_Expression> *> &
    current_violative_constraint_ptrs(void) const noexcept {
        return m_current_violative_constraint_ptrs;
    }

    /*************************************************************************/
    inline int number_of_violative_constraints(void) const noexcept {
        return m_number_of_violative_constraints;
    }

    /*************************************************************************/
    inline const std::vector<int> &violative_constraint_positions(
        void) const noexcept {
        return m_violative_constraint_positions;
    }

    /*************************************************************************/
    inline bool is_violative_constraint(
        const int a_GLOBAL_INDEX) const noexcept {
        return m_violative_constraint_positions[a_GLOBAL_INDEX] >= 0;
    }

    /*************************************************************************/
    inline const std::vector<
        model_component::Variable<T_Variable, T_Expression> *> &
    objective_improvable_variable_ptrs(void) const noexcept {
        return m_objective_improvable_variable_ptrs;
    }

    /*************************************************************************/
    inline const std::vector<
        model_component::Variable<T_Variable, T_Expression> *> &
    feasibility_improvable_variable_ptrs(void) const noexcept {
        return m_feasibility_improvable_variable_ptrs;
    }

    /*************************************************************************/
    inline std::vector<
        std::pair<model_component::Variable<T_Variable, T_Expression> *,
                  model_component::Variable<T_Variable, T_Expression> *>> &
    flippable_variable_ptr_pairs(void) {
        return m_flippable_variable_ptr_pairs;
    }

    /*************************************************************************/
    inline neighborhood::Neighborhood<T_Variable, T_Expression> &neighborhood(
        void) noexcept {
        return m_neighborhood;
    }

    /*************************************************************************/
    inline preprocess::ProblemSizeReducer<T_Variable, T_Expression> &
    problem_size_reducer(void) noexcept {
        return m_problem_size_reducer;
    }

    /*************************************************************************/
    inline preprocess::PartialFeasibleEnumerator<T_Variable, T_Expression> &
    partial_feasible_enumerator(void) noexcept {
        return m_partial_feasible_enumerator;
    }

    /*************************************************************************/
    inline const preprocess::PartialFeasibleEnumerator<T_Variable,
                                                       T_Expression> &
    partial_feasible_enumerator(void) const noexcept {
        return m_partial_feasible_enumerator;
    }

    /*************************************************************************/
    inline preprocess::DependentIntegerVariableExtractor<T_Variable,
                                                         T_Expression> &
    dependent_integer_variable_extractor(void) noexcept {
        return m_dependent_integer_variable_extractor;
    }

    /*************************************************************************/
    inline preprocess::DependentBinaryVariableExtractor<T_Variable,
                                                        T_Expression> &
    dependent_binary_variable_extractor(void) noexcept {
        return m_dependent_binary_variable_extractor;
    }

    /*************************************************************************/
    inline preprocess::DependentVariableEliminator<T_Variable, T_Expression> &
    dependent_variable_eliminator(void) noexcept {
        return m_dependent_variable_eliminator;
    }

    /*************************************************************************/
    inline preprocess::Verifier<T_Variable, T_Expression> &verifier(
        void) noexcept {
        return m_verifier;
    }

    /*************************************************************************/
    inline model_handler::Reference<T_Variable, T_Expression> &reference(
        void) noexcept {
        return m_reference;
    }

    /*************************************************************************/
    inline const model_handler::Reference<T_Variable, T_Expression> &reference(
        void) const noexcept {
        return m_reference;
    }

    /*************************************************************************/
    inline model_handler::Reference<T_Variable, T_Expression> &
    reference_original(void) noexcept {
        return m_reference_original;
    }

    /*************************************************************************/
    inline const model_handler::Reference<T_Variable, T_Expression> &
    reference_original(void) const noexcept {
        return m_reference_original;
    }

    /*************************************************************************/
    inline model_handler::Builder<T_Variable, T_Expression> &builder(
        void) noexcept {
        return m_builder;
    }

    /*************************************************************************/
    inline model_handler::ComponentCreator<T_Variable, T_Expression> &
    component_creator(void) noexcept {
        return m_component_creator;
    }

    /*************************************************************************/
    inline model_handler::Evaluator<T_Variable, T_Expression> &evaluator(
        void) noexcept {
        return m_evaluator;
    }

    /*************************************************************************/
    inline model_handler::Updater<T_Variable, T_Expression> &updater(
        void) noexcept {
        return m_updater;
    }

    /*************************************************************************/
    inline const model_handler::Printer<T_Variable, T_Expression> &printer(
        void) const noexcept {
        return m_printer;
    }

    /*************************************************************************/
    inline model_handler::MIPHandler<T_Variable, T_Expression> &mip_handler(
        void) noexcept {
        return m_mip_handler;
    }

    /*************************************************************************/
    inline model_handler::ModelOPBHandler<T_Variable, T_Expression> &
    opb_handler(void) noexcept {
        return m_opb_handler;
    }

    /*************************************************************************/
    inline model_handler::ModelWCNFHandler<T_Variable, T_Expression> &
    wcnf_handler(void) noexcept {
        return m_wcnf_handler;
    }

    /*************************************************************************/
    inline model_handler::ModelJSONHandler<T_Variable, T_Expression> &
    json_handler(void) {
        return m_json_handler;
    }

    /*************************************************************************/
    inline model_handler::MatrixModelHandler<T_Variable, T_Expression> &
    matrix_model_handler(void) noexcept {
        return m_matrix_model_handler;
    }

    /*************************************************************************/
    inline model_handler::InitialSolutionHandler<T_Variable, T_Expression> &
    initial_solution_handler(void) noexcept {
        return m_initial_solution_handler;
    }

    /*************************************************************************/
    inline model_handler::StateExporter<T_Variable, T_Expression> &
    state_exporter(void) noexcept {
        return m_state_exporter;
    }

    /*************************************************************************/
    inline const model_handler::StateExporter<T_Variable, T_Expression> &
    state_exporter(void) const noexcept {
        return m_state_exporter;
    }

    /*************************************************************************/
    inline model_handler::Inspector<T_Variable, T_Expression> &inspector(
        void) noexcept {
        return m_inspector;
    }

    /*************************************************************************/
    inline const model_handler::Inspector<T_Variable, T_Expression> &inspector(
        void) const noexcept {
        return m_inspector;
    }
};
using IPModel = Model<int, double>;
}  // namespace printemps::model
#endif
/*****************************************************************************/
// END
/*****************************************************************************/