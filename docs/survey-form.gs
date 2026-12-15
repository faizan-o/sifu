// Creates the survey as a Google Form in your own Google Drive.
// Paste into script.google.com, press Run, then open the links in the log.

function createSurvey() {
  const form = FormApp.create('How do you learn and teach difficult topics?');
  form.setDescription("A 3-minute survey for a first-semester programming project. We don't collect names or emails.")
      .setProgressBar(true)
      .setConfirmationMessage('Thank you! Your answers help us decide what to build.');

  const choice = (title, options, other, required) => {
    const item = form.addMultipleChoiceItem().setTitle(title).setChoiceValues(options);
    if (other) item.showOtherOption(true);
    return item.setRequired(!!required);
  };
  const checks = (title, options, other) => {
    const item = form.addCheckboxItem().setTitle(title).setChoiceValues(options);
    if (other) item.showOtherOption(true);
    return item;
  };
  const scale = (title, low, high) =>
    form.addScaleItem().setTitle(title).setBounds(1, 5).setLabels(low, high).setRequired(true);

  // ---- Section 1: about you ----
  const role = form.addMultipleChoiceItem().setTitle('Which describes you best?').setRequired(true);
  form.addListItem().setTitle('What do you mainly study or teach?').setRequired(true)
      .setChoiceValues(['Computing', 'Engineering', 'Maths or science', 'Business or social sciences',
                        'Medical', 'School level', 'Other']);

  // ---- Section 2: students ----
  const students = form.addPageBreakItem().setTitle('For students');
  choice('When did you last struggle with a topic after it was taught in class?',
         ['This week', 'This month', 'This semester', 'Longer ago', "I can't remember"], false, true);
  checks('What did you do about it?',
         ['Watched videos', 'Asked a friend', 'Asked the teacher', 'Used an AI chatbot',
          'Read the book or slides', 'Solved practice questions', 'Nothing'], true);
  choice('When you practise on your own, how soon do you usually find out if your answer is right?',
         ['Immediately', 'Same day', 'Within a week', 'Later than that', 'Usually never'], false, true);
  scale('How often do your courses give you interactive exercises, where you build, drag or predict something rather than only read or watch?',
        'Never', 'Every week');
  choice('Have you used an interactive learning app such as Brilliant, Duolingo or Khan Academy?',
         ['Yes, I still do', 'Yes, but I stopped', 'No'], false, true);
  checks('If you stopped or never started, why?',
         ['Too expensive', "Didn't match my course", 'Needed internet', 'Lost interest',
          "Didn't know about them", "Doesn't apply"], true);
  choice('How much do you spend per month on learning apps or online courses?',
         ['Nothing', 'Under Rs 500', 'Rs 500–1,500', 'More than Rs 1,500'], false, true);

  // ---- Section 3: teachers ----
  const teachers = form.addPageBreakItem().setTitle('For teachers');
  checks('How do you usually give students practice?',
         ['Paper worksheets', 'Slides', 'Google Forms or LMS quizzes', 'Lab tasks',
          'Interactive tools', "I don't"], true);
  choice("Have you ever wanted to make an interactive exercise but didn't?",
         ['Yes, more than once', 'Yes, once', 'No', 'I have made one'], false, true);
  checks('What stopped you?',
         ['Needs programming', 'Takes too long', 'Tools cost money', "Didn't know a tool for it",
          'Poor internet or equipment', 'Nothing stopped me'], true);
  choice('How long would you be willing to spend making one interactive exercise?',
         ['Under 10 minutes', '10–30 minutes', '30–60 minutes', 'Over an hour', 'None'], false, true);
  form.addTextItem().setTitle("How do you find out which students didn't understand a topic?");

  // ---- Section 4: everyone ----
  const everyone = form.addPageBreakItem().setTitle('One idea')
      .setHelpText('Imagine a free desktop app where teachers build interactive lessons without programming, and students solve them with instant feedback, even offline.');
  scale('How likely would you be to use it this semester?', 'Definitely not', 'Definitely');
  checks('Which of these would you actually use? (Choose up to 3)',
         ['Multiple choice', 'Fill in the blanks', 'Putting steps in order', 'Predicting what code does',
          'Building logic circuits', 'Timed quizzes', 'Guiding a character with commands', 'None'])
      .setValidation(FormApp.createCheckboxValidation()
          .setHelpText('Please choose at most 3.').requireSelectAtMost(3).build());
  form.addTextItem().setTitle('What would stop you from using it?');
  form.addParagraphTextItem()
      .setTitle('Think of the last topic you found hard to learn or teach. What made it hard?');

  // ---- Who sees which section ----
  role.setChoices([
    role.createChoice('Student', students),
    role.createChoice('Teacher, lab instructor or tutor', teachers)
  ]);
  teachers.setGoToPage(everyone);   // the page before this break (students) goes on to "everyone"

  // Not every Google account has these settings, so a refusal is not an error.
  try { form.setCollectEmail(false); } catch (e) { Logger.log('Check the email setting yourself: ' + e); }
  try { form.setPublished(true); } catch (e) { Logger.log('Press Publish in the form yourself: ' + e); }

  Logger.log('Edit the form:  ' + form.getEditUrl());
  Logger.log('Send this link: ' + form.getPublishedUrl());
}
