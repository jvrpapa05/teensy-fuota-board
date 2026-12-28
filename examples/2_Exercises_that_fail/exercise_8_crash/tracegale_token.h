// The enrollment token of your Tracegale project: paste it between the quotes.
// It is in the Tracegale web app, under Devices > Enrollment keys > New key.
//
// It is a secret: do not put this file into Git, or send it around with a token in it.
// The build reads this file by itself, so the sketch does not include it.
#define TRACEGALE_ENROLL_TOKEN ""  // "tge_..."

// Only for Sketch > Upload Using Programmer, which sends updates from here to Tracegale. This token is in the web app
// under your name (at the foot of the sidebar) > Your account > New token: Read and write for Crashes and for Updates.
#define TRACEGALE_API_TOKEN ""  // "tg_..."

// Only if you have more than one project there: its short name, from the same page, under Your projects.
#define TRACEGALE_PROJECT ""

// Who gets the update with Tools > Programmer > Tracegale: upload and rollout. "" is for ALL boards, as in the web app.
// Or only the boards in a cohort, such as "test", which you set on a board's page there. Keep the line in any case.
#define TRACEGALE_ROLLOUT_COHORT ""
