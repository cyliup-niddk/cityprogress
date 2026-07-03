#include <iostream>
#include <fstream>
#include <vector>
#include <string>
#include <cmath>
#include <map>
#include <algorithm>

// Represents each Tier's unique coordinate array and its category sequence string
class CategoryString {
public:
    int tier;
    std::vector<double> coordinates; 
    std::string sequence_string;     

    CategoryString() : tier(0), sequence_string("") {}
    CategoryString(int t, const std::vector<double>& coords, const std::string& seq)
        : tier(t), coordinates(coords), sequence_string(seq) {}

    void print() const {
        std::cout << "CategoryString(Tier=" << tier << ", String='" << sequence_string << "', Coords=[";
        for (size_t i = 0; i < coordinates.size(); ++i) {
            std::cout << coordinates[i] << (i == coordinates.size() - 1 ? "" : ", ");
        }
        std::cout << "])\n";
    }
};

// Represents a verified match object between two tiers, tracking indices and individual pair sums
class MatchResult {
public:
    int tier1;
    int tier2;
    std::string matching_substring;
    bool is_reverse;
    std::vector<double> coordinate_sums; // Holds the sum for each matched position index

    MatchResult(int t1, int t2, std::string sub, bool rev, const std::vector<double>& sums)
        : tier1(t1), tier2(t2), matching_substring(sub), is_reverse(rev), coordinate_sums(sums) {}

    void print() const {
        std::cout << ">> MatchObject: Tier " << tier1 << " <=> Tier " << tier2 
                  << " | Substring: '" << matching_substring << "'"
                  << " | Type: " << (is_reverse ? "Reverse Match" : "Standard Match") << "\n";
        std::cout << "   Positional Coordinate Sums: [";
        for (size_t i = 0; i < coordinate_sums.size(); ++i) {
            std::cout << coordinate_sums[i] << (i == coordinate_sums.size() - 1 ? "" : ", ");
        }
        std::cout << "]\n";
    }
};

// Helper function to dynamically map distance to a category based on the dictionary map
char getCategoryFromDict(double distance, const std::map<double, char>& category_dict) {
    for (const auto& pair : category_dict) {
        if (distance <= pair.first) return pair.second;
    }
    return 'X'; 
}

int getTier(double x_coord) {
    return std::round(x_coord / 100.0);
}

void process1DCities(const std::string& csv_filename, const std::map<double, char>& category_dict) {
    std::map<int, std::vector<double>> tier_groups;
    
    std::ifstream file(csv_filename);
    if (!file.is_open()) {
        std::cerr << "Error opening file: " << csv_filename << "\n";
        return;
    }

    std::string line;
    if (std::getline(file, line)) {} // Skip header row

    while (std::getline(file, line)) {
        if (line.empty()) continue;
        try {
            double x = std::stod(line);
            int tier = getTier(x);
            tier_groups[tier].push_back(x);
        } catch (...) {}
    }
    file.close();

    // Sort coordinates per tier small to large
    for (auto& pair : tier_groups) {
        std::sort(pair.second.begin(), pair.second.end());
    }

    // 1. Generate and Print All Longest Strings Per Tier
    std::cout << "--- Phase 1: Generated Tier Strings ---\n";
    std::map<int, CategoryString> category_string_objects;
    for (const auto& pair : tier_groups) {
        int tier = pair.first;
        const auto& coords_ordered = pair.second;
        std::string cat_str = "";

        for (size_t i = 0; i < coords_ordered.size() - 1; ++i) {
            double dist = std::abs(coords_ordered[i + 1] - coords_ordered[i]);
            cat_str += getCategoryFromDict(dist, category_dict);
        }

        if (!cat_str.empty()) {
            category_string_objects[tier] = CategoryString(tier, coords_ordered, cat_str);
            category_string_objects[tier].print();
        }
    }

    std::cout << "\n--- Phase 2: Overlap Analysis (Minimum 2 Category Overlap in Reverse Direction) ---\n";

    std::vector<int> tiers;
    for (const auto& pair : category_string_objects) {
        tiers.push_back(pair.first);
    }

    std::vector<MatchResult> discovered_matches;
    size_t min_match_len = 2;

    for (size_t i = 0; i < tiers.size(); ++i) {
        for (size_t j = i + 1; j < tiers.size(); ++j) {
            const auto& obj1 = category_string_objects[tiers[i]];
            const auto& obj2 = category_string_objects[tiers[j]];

            std::string s1 = obj1.sequence_string;
            std::string s2 = obj2.sequence_string;
            size_t max_len = std::min(s1.length(), s2.length());

            // Scan from longest down to min_match_len
            for (size_t len = max_len; len >= min_match_len; --len) {
                bool tier_pair_matched = false;
                for (size_t start1 = 0; start1 <= s1.length() - len; ++start1) {
                    std::string sub1 = s1.substr(start1, len);

                    for (size_t start2 = 0; start2 <= s2.length() - len; ++start2) {
                        std::string sub2 = s2.substr(start2, len);
                        std::string sub2_rev = sub2;
                        std::reverse(sub2_rev.begin(), sub2_rev.end());

                        // Enforces matching criteria
                        bool is_standard = (sub1 == sub2);
                        bool is_reverse = (sub1 == sub2_rev);

                        if (is_standard || is_reverse) {
                            std::vector<double> pair_sums;
                            
                            // Align category characters to calculate the coordinate sum pairs
                            for (size_t idx = 0; idx < len; ++idx) {
                                double coord1 = obj1.coordinates[start1 + idx];
                                double coord2;
                                
                                if (is_reverse) {
                                    // Reverse alignment maps the start position to the mirrored index offset
                                    coord2 = obj2.coordinates[start2 + (len - 1 - idx)];
                                } else {
                                    coord2 = obj2.coordinates[start2 + idx];
                                }
                                pair_sums.push_back(coord1 + coord2);
                            }

                            // Instantiate the new tracking object
                            discovered_matches.push_back(MatchResult(obj1.tier, obj2.tier, sub1, is_reverse, pair_sums));
                            tier_pair_matched = true;
                            break;
                        }
                    }
                    if (tier_pair_matched) break;
                }
                if (tier_pair_matched) break; // Break out to avoid duplicate shorter matches between same tiers
            }
        }
    }

    // Print all matches found meeting criteria
    for (const auto& match : discovered_matches) {
        match.print();
    }
}

int main() {
    std::map<double, char> distance_category_map = {
        {50.0, 'A'},
        {102.0, 'B'},
        {125.0, 'C'},
        {234.0, 'D'}
    };

    // Formats a custom dummy CSV mimicking your alignment rules
    std::ofstream outfile("cities_1d.csv");
    outfile << "x\n";
    // Tier 1 sequence results in "AB"
    outfile << "100.0\n"; 
    outfile << "140.0\n";  // Dist = 40 -> 'A'
    outfile << "220.0\n";  // Dist = 80 -> 'B'
    // Tier 5 sequence results in "BA" (Mirror reverse overlap match of "AB")
    outfile << "480.0\n"; 
    outfile << "560.0\n";  // Dist = 80 -> 'B'
    outfile << "600.0\n";  // Dist = 40 -> 'A'
    outfile.close();

    process1DCities("cities_1d.csv", distance_category_map);
    return 0;
}
