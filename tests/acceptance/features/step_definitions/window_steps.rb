Given('the application has opened a test document') do
  @application = DesktopApplication.new
  @application.start
end

When('I send the {string} shortcut to the window') do |shortcut|
  @application.press(shortcut)
end

Then('the application exits successfully') do
  @application.expect_successful_exit
end

After do
  @application&.close
end
