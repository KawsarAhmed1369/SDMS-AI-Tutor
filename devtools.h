#ifndef DEVTOOLS_H
#define DEVTOOLS_H

#include <string>
#include <vector>

bool devParseDate(const std::string& text, int& y, int& m, int& d);
bool devIsValidDate(const std::string& text);
bool devDateToDays(const std::string& text, int& days);
std::string devDaysToDate(int days);
int devDaysBetween(const std::string& startDate, const std::string& endDate);
std::string devAddDays(const std::string& dateStr, int daysToAdd);
std::string devToday();
int devWeekdayIndex(const std::string& dateStr);
std::string devWeekdayName(const std::string& dateStr);

bool devIsValidTime(const std::string& text);
int devTimeToMinutes(const std::string& text);

const std::vector<std::string>& devTalentCategories();
const std::vector<std::string>& devTalentLevels();
int devTalentPoints(const std::string& level);
const std::vector<std::string>& devEventTypes();
const std::vector<std::string>& devStudentEventRoles();
const std::vector<std::string>& devTeacherEventRoles();
const std::vector<std::string>& devWeekdays();

std::vector<std::string> devReadLines(const std::string& fileName);
bool devWriteLines(const std::string& fileName, const std::vector<std::string>& lines);

bool devParseInt(const std::string& text, int& out);
bool devParseDouble(const std::string& text, double& out);
std::string devFmtDouble(double val, int places);
std::string devNextPrefixedId(const std::vector<std::string>& existingIds, const std::string& prefix, int width);

std::string devReadBoundedLine(const std::string& prompt, size_t maxLen);
std::string devReadDate(const std::string& prompt, bool allowFuture, bool allowPast);
std::string devReadTime(const std::string& prompt);
int devChooseFromList(const std::string& title, const std::vector<std::string>& items);

#endif
