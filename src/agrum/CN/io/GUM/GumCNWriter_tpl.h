    // one credal set per row of the CPT, written as it was given: vertices, intervals or
    // constraints
    using Spec            = typename CredalNet< GUM_SCALAR >::CredalSetSpecification;
    content["credalSets"] = ordered_json::object();
    for (const auto node: bn.nodes()) {
      const Size size  = bn.variable(node).domainSize();
      const Size nrows = bn.cpt(node).domainSize() / size;
      const auto lower = values(cn.minBN().cpt(node));
      const auto upper = values(cn.maxBN().cpt(node));

      ordered_json rows = ordered_json::array();
      for (Idx row = 0; row < nrows; ++row) {
        ordered_json set;
        switch (cn.credalSetSpecification(node, row)) {
          case Spec::Vertices : set["vertices"] = cn.srcCredalSets()[node][row]; break;
          case Spec::LinearConstraints : {
            const auto& constraints = cn.linearConstraints(node, row);
            set["A"]                = constraints.A;
            set["b"]                = constraints.b;
            set["Aeq"]              = constraints.Aeq;
            set["beq"]              = constraints.beq;
            break;
          }
          case Spec::Intervals : {
            const auto begin = static_cast< std::ptrdiff_t >(row * size);
            const auto end   = static_cast< std::ptrdiff_t >((row + 1) * size);
            set["min"] = std::vector< GUM_SCALAR >(lower.begin() + begin, lower.begin() + end);
            set["max"] = std::vector< GUM_SCALAR >(upper.begin() + begin, upper.begin() + end);
            break;
          }
        }
        rows.push_back(std::move(set));
      }
      content["credalSets"][bn.variable(node).name()] = std::move(rows);
    }

