#ifndef PROMPT_STATE_H
#define PROMPT_STATE_H

class PromptState {
public:
    void recordApplicationLaunch() const;
    void recordReportCompleted() const;
    bool shouldShowPrompt() const;
    void recordPromptShown() const;
    void snoozeForDays(int days) const;
    void dismissPermanently() const;
    void recordFeedbackSubmitted() const;

private:
    static constexpr int DefaultCooldownDays = 7;
    static constexpr int MinLaunchesBeforePrompt = 3;
    static constexpr int MinReportsBeforePrompt = 1;

    static constexpr const char* LaunchCountKey = "app/launch_count";
    static constexpr const char* ReportsCountKey = "feedback/reports_count";
    static constexpr const char* LastPromptTimeKey = "feedback/last_prompt";
    static constexpr const char* SnoozedUntilKey = "feedback/snoozed_until";
    static constexpr const char* NeverAskKey = "feedback/never_ask";
    static constexpr const char* SubmittedKey = "feedback/has_submitted";
};

#endif // PROMPT_STATE_H
