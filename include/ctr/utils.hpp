#ifndef CTR_UTILS_HPP
#define CTR_UTILS_HPP

namespace ctr_utils {
  std::vector<std::vector<std::string>> parse_input_with_separator(std::string const& input_path, std::string const& separators = " ") {
    std::ifstream input(input_path);
    std::vector<std::vector<std::string>> parsed;
    std::string in;
    uint32_t sep_id = 0;
    uint32_t sep_size = (uint32_t) separators.size();
    while(std::getline(input, in)) {
      uint32_t in_size = (uint32_t) in.size();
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
        uint32_t parsed_size = (uint32_t) parsed.size();
        parsed.push_back(parsed_line);
      } 
    input.close();
    return parsed;
  }

}

#endif //CTR_UTILS_HPP
