#pragma once

namespace rct_utils { 
  std::vector<std::string> parse_line(std::string const &in, std::string const &separators = " ") {
    uint32_t in_size = (uint32_t) in.size();
    uint32_t sep_id = 0;
    uint32_t sep_size = (uint32_t) separators.size();
    auto separator_pos = in.find(separators[sep_id%sep_size]);
    sep_id++;
    uint32_t pos = 0;
    std::vector<std::string> parsed_line;
    do {
      parsed_line.push_back(in.substr(pos, separator_pos - pos));
      pos = separator_pos + 1;
      separator_pos = in.find(separators[sep_id%sep_size], separator_pos + 1);
      sep_id++;
    } while(separator_pos != std::string::npos);
    parsed_line.push_back(in.substr(pos, in_size - pos));
    return parsed_line;
  }

  std::vector<std::vector<std::string>> parse_input_with_separator(std::string const& input_path, std::string const& separators = " ") {
    std::ifstream input(input_path);
    std::vector<std::vector<std::string>> parsed;
    std::string in;
    while(std::getline(input, in)) {
      parsed.push_back(parse_line(in, separators));
    }
    input.close();
    return parsed;
  }

}
