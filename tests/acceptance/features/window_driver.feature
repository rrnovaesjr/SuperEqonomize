Feature: Application window automation
  Scenario: Quit the application using a keyboard shortcut
    Given the application has opened a test document
    When I send the "ctrl+q" shortcut to the window
    Then the application exits successfully
