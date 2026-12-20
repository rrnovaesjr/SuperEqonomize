Feature: User manual

  Scenario: The manual displays the repository version
    Given the project version is defined in the VERSION file
    When I read the heading on the manual's title page
    Then the manual version should match the project version
